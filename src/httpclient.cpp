
#include <new>
#include <utility>

#include <boost/asio/ssl.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ip/address.hpp>
#include <boost/algorithm/string/predicate.hpp>

#include <openssl/err.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>
#include <openssl/x509_vfy.h>

#if defined(__APPLE__)
    // Programs using this file must link with: -framework Security -framework CoreFoundation
    #include <CoreFoundation/CoreFoundation.h>
    #include <Security/Security.h>
#endif

#include "httpclient.h"
//-----------------------------------------------------------------------------

namespace beast = boost::beast;
namespace http  = beast::http;
namespace net   = boost::asio;
namespace ssl   = net::ssl;
namespace errc  = boost::system::errc;
using     tcp   = net::ip::tcp;
//-----------------------------------------------------------------------------

namespace Stream::Http
{
    namespace
    {
        // Single place where exceptions are turned into error codes
        template<class Function>
        beast::error_code Guard(Function &&function) noexcept
        {
        #ifndef BOOST_NO_EXCEPTIONS
            try {
                return function();
            }
            catch (const boost::system::system_error &e) { return e.code(); }
            catch (const std::bad_alloc&) { return errc::make_error_code(errc::not_enough_memory); }
            catch (...) { return errc::make_error_code(errc::io_error); }
        #else
            return function();
        #endif
        }

        // Deadline for the next asynchronous operations; zero means no limit
        void SetDeadline(beast::tcp_stream &stream, std::chrono::milliseconds timeout)
        {
            if (timeout.count() > 0)
                stream.expires_after(timeout);
            else
                stream.expires_never();
        }

    #if defined(__APPLE__)
        // EXPERIMENTAL AND UNTESTED. Adds the macOS system root certificates to OpenSSL.
        // The trust settings configured in Keychain Access (such as "Never Trust") are NOT
        // applied: OpenSSL only sees the certificates, not those settings.
        void LoadMacRoots(SSL_CTX *ctx)
        {
            CFArrayRef anchors = nullptr;
            if (SecTrustCopyAnchorCertificates(&anchors) != errSecSuccess || !anchors)
                return;

            X509_STORE *store = SSL_CTX_get_cert_store(ctx);   // owned by ctx, not freed here

            for (CFIndex i = 0; i < CFArrayGetCount(anchors); ++i)
            {
                auto cert = static_cast<SecCertificateRef>(const_cast<void *>(CFArrayGetValueAtIndex(anchors, i)));
                CFDataRef der = SecCertificateCopyData(cert);
                if (!der)
                    continue;

                const unsigned char *bytes = CFDataGetBytePtr(der);
                X509 *x509 = d2i_X509(nullptr, &bytes, static_cast<long>(CFDataGetLength(der)));
                if (x509)
                {
                    X509_STORE_add_cert(store, x509);   // the store takes its own reference
                    X509_free(x509);
                }

                CFRelease(der);
            }

            CFRelease(anchors);
            ERR_clear_error();   // ignore leftovers such as duplicated certificates
        }
    #endif
    }

    /*******************************************************************************
    *                                  INTERFACE                                   *
    *******************************************************************************/

    class HttpStream
    {
    protected:

        Timeouts timeouts;
        net::io_context ioc;
        std::string host_, port_;   // Destination of the current connection
        beast::flat_buffer buffer;

        // Runs one asynchronous operation to completion on the calling thread.
        // Nothing outlives this call, so handlers may capture by reference.
        template<class Start>
        beast::error_code Run(tcp::socket &socket, Start &&start) noexcept
        {
            beast::error_code result = net::error::operation_aborted;

            const beast::error_code failure = Guard([&]() -> beast::error_code {
                ioc.restart();
                start(result);
                ioc.run();
                return {};
            });

            if (failure)
            {
                // Do not leave with a pending handler that refers to 'result'
                beast::error_code ignored;
                socket.close(ignored);
                Guard([&]() -> beast::error_code { ioc.restart(); ioc.run(); return {}; });
                return failure;
            }

            return result;
        }

    public:

        virtual ~HttpStream() = default;
        virtual bool IsConnected() const noexcept                                                 = 0;
        virtual void Close(beast::error_code &ec)                                                 = 0;
        virtual ConnectedEndpoints GetEndpoints(beast::error_code &ec)                            = 0;
        virtual std::size_t WriteHeader(StreamingRequest &serializer, beast::error_code &ec)      = 0;
        virtual std::size_t Write(StreamingRequest &serializer, beast::error_code &ec)            = 0;
        virtual std::size_t Write(http::message_generator&& msg, beast::error_code& ec)           = 0;
        virtual std::size_t Read(http::basic_parser<false> &parser, beast::error_code &ec)        = 0;
        virtual void Connect(std::string_view host, std::string_view port, beast::error_code &ec) = 0;
        virtual void Connect(const tcp::resolver::results_type &endpoints, beast::error_code &ec) = 0;

        // TLS options: only SecureHttpStream uses them ignored with plain http.
        virtual void SetCaFile(std::string)     noexcept {}
        virtual void SetTlsGroups(std::string)  noexcept {}
        void SetTimeouts(const Timeouts& value) noexcept { timeouts = value; }
    };

    /*******************************************************************************
    *                       COMMON CODE FOR PLAIN AND TLS                          *
    *******************************************************************************/

    template<class StreamType>
    class BasicHttpStream : public HttpStream
    {
    protected:

        std::unique_ptr<StreamType> stream;   // nullptr == not connected

        // Closes TCP and releases the connection, without any TLS exchange.
        // Returns the first relevant error; callers aborting a failure ignore it.
        beast::error_code CloseTransport() noexcept
        {
            beast::error_code result;

            if (stream)
            {
                tcp::socket &socket = beast::get_lowest_layer(*stream).socket();

                // A timeout leaves the socket already closed
                if (socket.is_open())
                {
                    beast::error_code shutdownError, closeError;

                    socket.shutdown(tcp::socket::shutdown_both, shutdownError);
                    if (shutdownError == net::error::not_connected)
                        shutdownError = {};

                    socket.close(closeError);
                    result = shutdownError ? shutdownError : closeError;
                }

                stream.reset();
            }

            buffer.clear();
            host_.clear();
            port_.clear();

            return result;
        }

        // true: there is already a connection and Connect must do nothing else
        bool AlreadyConnected(std::string_view host, std::string_view port, beast::error_code &ec) const
        {
            if (!stream)
                return false;

            if (!boost::algorithm::iequals(host, host_) || port != port_)
                ec = net::error::already_connected;

            return true;
        }

        // TCP connect. The deadline set here also applies to the TLS handshake.
        beast::error_code ConnectTcp(const tcp::resolver::results_type *endpoints)
        {
            tcp::resolver::results_type resolved;
            beast::error_code ec;

            if (!endpoints)
            {
                tcp::resolver resolver(ioc);
                resolved = resolver.resolve(host_, port_, ec);
                if (ec)
                    return ec;
                endpoints = &resolved;
            }

            beast::tcp_stream &transport = beast::get_lowest_layer(*stream);
            SetDeadline(transport, timeouts.connect);

            return Run(transport.socket(), [&](beast::error_code &out) {
                transport.async_connect(*endpoints, [&out](beast::error_code e, tcp::endpoint) { out = e; });
            });
        }

    public:

        bool IsConnected() const noexcept override { return stream != nullptr; }

        ConnectedEndpoints GetEndpoints(beast::error_code &ec) override
        {
            ConnectedEndpoints result;

            if (!stream)
            {
                ec = net::error::not_connected;
                return result;
            }

            ec = Guard([&]() -> beast::error_code {
                beast::error_code error;

                tcp::socket &socket = beast::get_lowest_layer(*stream).socket();

                const tcp::endpoint remote = socket.remote_endpoint(error);
                if (error)
                    return error;

                const tcp::endpoint local = socket.local_endpoint(error);
                if (error)
                    return error;

                result.local  = { local.port(),  local.address().to_string()  };
                result.remote = { remote.port(), remote.address().to_string() };
                return {};
            });

            return result;
        }

        std::size_t WriteHeader(StreamingRequest &serializer, beast::error_code &ec) override
        {
            std::size_t bytes = 0;

            if (!stream)
            {
                ec = net::error::not_connected;
                return bytes;
            }

            ec = Run(beast::get_lowest_layer(*stream).socket(), [&](beast::error_code &out) {
                SetDeadline(beast::get_lowest_layer(*stream), timeouts.write);
                http::async_write_header(*stream, serializer,
                    [&out, &bytes](beast::error_code e, std::size_t n) { out = e; bytes = n; });
            });

            if (ec)
                CloseTransport();

            return bytes;
        }

        std::size_t Write(StreamingRequest &serializer, beast::error_code &ec) override
        {
            std::size_t bytes = 0;

            if (!stream)
            {
                ec = net::error::not_connected;
                return bytes;
            }

            while (!ec && !serializer.is_done())
            {
                ec = Run(beast::get_lowest_layer(*stream).socket(), [&](beast::error_code &out) {
                    // Renewed on every step: it limits inactivity, not the whole upload
                    SetDeadline(beast::get_lowest_layer(*stream), timeouts.write);
                    http::async_write_some(*stream, serializer,
                        [&out, &bytes](beast::error_code e, std::size_t n) { out = e; bytes += n; });
                });
            }

            // need_buffer: the caller's buffer_body has no more data for now. Not a failure.
            if (ec && ec != http::error::need_buffer)
                CloseTransport();

            return bytes;
        }

        std::size_t Write(http::message_generator&& msg, beast::error_code& ec) override
        {
            std::size_t bytes = 0;

            if (!stream)
            {
                ec = net::error::not_connected;
                return bytes;
            }

            ec = Run(beast::get_lowest_layer(*stream).socket(), [&](beast::error_code& out) {
                SetDeadline(beast::get_lowest_layer(*stream), timeouts.write);
                beast::async_write(*stream, std::move(msg),
                    [&out, &bytes](beast::error_code e, std::size_t n) { out = e; bytes = n; });
                });

            if (ec)
                CloseTransport();

            return bytes;
        }

        std::size_t Read(http::basic_parser<false> &parser, beast::error_code &ec) override
        {
            std::size_t bytes = 0;

            if (!stream)
            {
                ec = net::error::not_connected;
                return bytes;
            }

            while (!ec && !parser.is_done())
            {
                ec = Run(beast::get_lowest_layer(*stream).socket(), [&](beast::error_code &out) {
                    // Renewed on every step: it limits inactivity, not the whole response
                    SetDeadline(beast::get_lowest_layer(*stream), timeouts.read);
                    http::async_read_some(*stream, buffer, parser,
                        [&out, &bytes](beast::error_code e, std::size_t n) { out = e; bytes += n; });
                });
            }

            // need_buffer: the caller's buffer_body is full. Not a failure, the connection
            // stays open and the caller decides what to do.
            if ((ec && ec != http::error::need_buffer) ||
                (!ec && parser.is_done() && !parser.keep_alive()))
                CloseTransport();

            return bytes;
        }
    };

    /*******************************************************************************
    *                                    PLAIN                                     *
    *******************************************************************************/

    class PlainHttpStream : public BasicHttpStream<beast::tcp_stream>
    {
    private:

        void Open(std::string_view host, std::string_view port,
                  const tcp::resolver::results_type *endpoints, beast::error_code &ec)
        {
            ec = Guard([&]() -> beast::error_code {
                if (AlreadyConnected(host, port, ec))
                    return ec;

                host_.assign(host);
                port_.assign(port);

                stream.reset(new (std::nothrow) beast::tcp_stream(ioc));
                if (!stream)
                    return errc::make_error_code(errc::not_enough_memory);

                const beast::error_code error = ConnectTcp(endpoints);
                if (error)
                    CloseTransport();

                return error;
            });

            // An exception may have left a half-built connection behind
            if (ec && ec != net::error::already_connected)
                CloseTransport();
        }

    public:

        void Connect(std::string_view host, std::string_view port, beast::error_code &ec) override
        {
            if (host.empty() || port.empty())
                ec = net::error::host_not_found;
            else
                Open(host, port, nullptr, ec);
        }

        void Connect(const tcp::resolver::results_type &endpoints, beast::error_code &ec) override
        {
            if (endpoints.empty())
            {
                ec = net::error::host_not_found;
                return;
            }

            ec = Guard([&]() -> beast::error_code {
                std::string host = endpoints.begin()->host_name();
                if (host.empty())
                    host = endpoints.begin()->endpoint().address().to_string();

                beast::error_code error;
                Open(host, endpoints.begin()->service_name(), &endpoints, error);
                return error;
            });
        }

        void Close(beast::error_code &ec) override
        {
            if (!stream)
                return;

            ec = CloseTransport();
        }
    };

    /*******************************************************************************
    *                                     TLS                                      *
    *******************************************************************************/

    class SecureHttpStream : public BasicHttpStream<beast::ssl_stream<beast::tcp_stream>>
    {
    private:

        std::unique_ptr<ssl::context> ctx;
        std::string caFile;
        std::string tlsGroups;
        bool tlsChanged = false;   // The TLS context must be rebuilt (CA file or groups changed)

        void Open(std::string_view host, std::string_view port,
                  const tcp::resolver::results_type *endpoints, beast::error_code &ec)
        {
            ec = Guard([&]() -> beast::error_code {
                if (AlreadyConnected(host, port, ec))
                    return ec;

                // An embedded '\0' would make OpenSSL verify a truncated name
                if (host.find('\0') != std::string_view::npos)
                    return net::error::invalid_argument;

                beast::error_code error;

                // The context is created once, and again if the CA file or the groups change
                if (!ctx || tlsChanged)
                {
                    std::unique_ptr<ssl::context> context(new (std::nothrow) ssl::context(ssl::context::tls_client));
                    if (!context)
                        return errc::make_error_code(errc::not_enough_memory);

                    context->set_verify_mode(ssl::verify_peer, error);
                    if (error)
                        return error;

                    context->set_default_verify_paths(error);
                    if (error)
                        return error;

                #if defined(_WIN32) && OPENSSL_VERSION_NUMBER >= 0x30200000L
                    // Windows system ROOT certificate store
                    if (SSL_CTX_load_verify_store(context->native_handle(), "org.openssl.winstore:") != 1)
                        return beast::error_code(static_cast<int>(::ERR_get_error()), net::error::get_ssl_category());
                #endif

                #if defined(__APPLE__)
                    LoadMacRoots(context->native_handle());   // Experimental, see httpclient.h
                #endif

                    if (!caFile.empty())
                    {
                        context->load_verify_file(caFile, error);
                        if (error)
                            return error;
                    }

                    if (!tlsGroups.empty() &&
                        SSL_CTX_set1_groups_list(context->native_handle(), tlsGroups.c_str()) != 1)
                    {
                        ERR_clear_error();
                        return net::error::invalid_argument;
                    }

                    ctx = std::move(context);
                    tlsChanged = false;
                }

                host_.assign(host);
                port_.assign(port);

                stream.reset(new (std::nothrow) beast::ssl_stream<beast::tcp_stream>(ioc, *ctx));
                if (!stream)
                    return errc::make_error_code(errc::not_enough_memory);

                // The certificate must belong to the destination. IP literals and
                // DNS names are checked differently, and SNI only admits names.
                SSL *handle = stream->native_handle();

                beast::error_code notAnAddress;
                net::ip::make_address(host_, notAnAddress);

                bool configured = false;
                if (notAnAddress)   // DNS name
                {
                    SSL_set_hostflags(handle, X509_CHECK_FLAG_NO_PARTIAL_WILDCARDS);
                    configured = SSL_set_tlsext_host_name(handle, host_.c_str()) && // SNI
                #if defined(OPENSSL_VERSION_MAJOR) && OPENSSL_VERSION_MAJOR >= 4    // SSL_set1_host is deprecated in 4.0
                    SSL_set1_dnsname(handle, host_.c_str()) == 1;        // Verification
                #else
                    SSL_set1_host(handle, host_.c_str()) == 1;           // Verification
                #endif
                }
                else                // IP literal (SSL_get0_param is not owned by us)
                    configured = X509_VERIFY_PARAM_set1_ip_asc(SSL_get0_param(handle), host_.c_str()) == 1;

                if (!configured)
                    error = net::error::invalid_argument;

                if (!error)
                    error = ConnectTcp(endpoints);
                if (!error)
                    error = Run(beast::get_lowest_layer(*stream).socket(), [&](beast::error_code &out) {
                        stream->async_handshake(ssl::stream_base::client,
                            [&out](beast::error_code e) { out = e; });
                    });

                if (error)
                    CloseTransport();

                return error;
            });

            if (ec && ec != net::error::already_connected)
                CloseTransport();
        }

    public:

        void SetCaFile(std::string path) noexcept override
        {
            caFile = std::move(path);
            tlsChanged = true;
        }

        void SetTlsGroups(std::string groups) noexcept override
        {
            tlsGroups = std::move(groups);
            tlsChanged = true;
        }

        void Connect(std::string_view host, std::string_view port, beast::error_code &ec) override
        {
            if (host.empty() || port.empty())
                ec = net::error::host_not_found;
            else
                Open(host, port, nullptr, ec);
        }

        void Connect(const tcp::resolver::results_type &endpoints, beast::error_code &ec) override
        {
            if (endpoints.empty())
            {
                ec = net::error::host_not_found;
                return;
            }

            ec = Guard([&]() -> beast::error_code {
                std::string host = endpoints.begin()->host_name();
                if (host.empty())
                    host = endpoints.begin()->endpoint().address().to_string();

                beast::error_code error;
                Open(host, endpoints.begin()->service_name(), &endpoints, error);
                return error;
            });
        }

        void Close(beast::error_code &ec) override
        {
            if (!stream)
                return;

            beast::tcp_stream &transport = beast::get_lowest_layer(*stream);

            // TLS shutdown exchanges data with the server, so it needs a deadline
            beast::error_code tls = Run(transport.socket(), [&](beast::error_code &out) {
                SetDeadline(transport, timeouts.shutdown);
                stream->async_shutdown([&out](beast::error_code e) { out = e; });
            });

            if (tls == net::error::eof ||
                tls == ssl::error::stream_truncated ||
                tls == net::error::not_connected)
                tls = {};

            const beast::error_code transportError = CloseTransport();
            ec = tls ? tls : transportError;
        }

        // If the consumer did not call Close(), the connection is closed here, always with the
        // same limit: the configured Timeouts::shutdown is not used, so the result is deterministic.
        ~SecureHttpStream() override
        {
            timeouts.shutdown = std::chrono::seconds(2);
            Guard([&]() -> beast::error_code {
                beast::error_code ignored;
                Close(ignored);
                return {};
            });

            stream.reset();   // Before 'ctx', which is destroyed first
        }
    };

    /*******************************************************************************
    *                                  HTTP CLIENT                                 *
    *                            PUBLIC IMPLEMENTATION                             *
    *******************************************************************************/

    // No TLS shutdown here: a destructor must not block on the network
    HttpClient::~HttpClient()                                      = default;
    HttpClient::HttpClient(HttpClient &&other) noexcept            = default;
    HttpClient& HttpClient::operator=(HttpClient &&other) noexcept = default;

    HttpClient::HttpClient(ProtocolType protocol, bool throws)
    {
    #ifndef BOOST_NO_EXCEPTIONS
        try {
    #endif
            if (protocol == ProtocolType::https)
                pimpl.reset(new (std::nothrow) SecureHttpStream());
            else
                pimpl.reset(new (std::nothrow) PlainHttpStream());
    #ifndef BOOST_NO_EXCEPTIONS
        }
        catch (...) {
            if (throws)
                throw;
        }

        if (throws && !pimpl)
            throw boost::system::system_error(errc::make_error_code(errc::not_enough_memory));
    #else
        static_cast<void>(throws);
    #endif
    }

    void HttpClient::SetTimeouts(const Timeouts &timeouts) noexcept
    {
        if (pimpl)
            pimpl->SetTimeouts(timeouts);
    }

    void HttpClient::SetCaFile(std::string path) noexcept
    {
        if (pimpl)
            pimpl->SetCaFile(std::move(path));
    }

    void HttpClient::SetTlsGroups(std::string groups) noexcept
    {
        if (pimpl)
            pimpl->SetTlsGroups(std::move(groups));
    }

    bool HttpClient::IsConnected() const noexcept
    {
        return pimpl && pimpl->IsConnected();
    }

    void HttpClient::Close(beast::error_code &ec)
    {
        ec.clear();
        if (pimpl)
            pimpl->Close(ec);
        else
            ec = errc::make_error_code(errc::not_enough_memory);
    }

    ConnectedEndpoints HttpClient::GetEndpoints(beast::error_code &ec)
    {
        ec.clear();
        if (pimpl)
            return pimpl->GetEndpoints(ec);

        ec = errc::make_error_code(errc::not_enough_memory);
        return {};
    }

    std::size_t HttpClient::WriteHeader(StreamingRequest &serializer, beast::error_code &ec)
    {
        ec.clear();
        if (pimpl)
            return pimpl->WriteHeader(serializer, ec);

        ec = errc::make_error_code(errc::not_enough_memory);
        return 0;
    }

    std::size_t HttpClient::Write(StreamingRequest &serializer, beast::error_code &ec)
    {
        ec.clear();
        if (pimpl)
            return pimpl->Write(serializer, ec);

        ec = errc::make_error_code(errc::not_enough_memory);
        return 0;
    }

    std::size_t HttpClient::Write(http::message_generator&& msg, beast::error_code& ec)
    {
        ec.clear();
        if (pimpl)
            return pimpl->Write(std::move(msg), ec);

        ec = errc::make_error_code(errc::not_enough_memory);
        return 0;
    }

    std::size_t HttpClient::Read(http::basic_parser<false> &parser, beast::error_code &ec)
    {
        ec.clear();
        if (pimpl)
            return pimpl->Read(parser, ec);

        ec = errc::make_error_code(errc::not_enough_memory);
        return 0;
    }

    void HttpClient::Connect(std::string_view host, std::string_view port, beast::error_code &ec)
    {
        ec.clear();
        if (pimpl)
            pimpl->Connect(host, port, ec);
        else
            ec = errc::make_error_code(errc::not_enough_memory);
    }

    void HttpClient::Connect(const tcp::resolver::results_type &endpoints, beast::error_code &ec)
    {
        ec.clear();
        if (pimpl)
            pimpl->Connect(endpoints, ec);
        else
            ec = errc::make_error_code(errc::not_enough_memory);
    }

#ifndef BOOST_NO_EXCEPTIONS
    void HttpClient::Close()
    {
        beast::error_code ec;
        Close(ec);
        if (ec)
            throw boost::system::system_error(ec);
    }

    ConnectedEndpoints HttpClient::GetEndpoints()
    {
        beast::error_code ec;
        ConnectedEndpoints endpoints = GetEndpoints(ec);
        if (ec)
            throw boost::system::system_error(ec);
        return endpoints;
    }

    std::size_t HttpClient::WriteHeader(StreamingRequest &serializer)
    {
        beast::error_code ec;
        const std::size_t bytes = WriteHeader(serializer, ec);
        if (ec)
            throw boost::system::system_error(ec);
        return bytes;
    }

    std::size_t HttpClient::Write(StreamingRequest &serializer)
    {
        beast::error_code ec;
        const std::size_t bytes = Write(serializer, ec);
        if (ec && ec != http::error::need_buffer)
            throw boost::system::system_error(ec);
        return bytes;
    }

    std::size_t HttpClient::Write(http::message_generator&& msg)
    {
        beast::error_code ec;
        const std::size_t bytes = Write(std::move(msg), ec);
        if (ec)
            throw boost::system::system_error(ec);
        return bytes;
    }

    std::size_t HttpClient::Read(http::basic_parser<false> &parser)
    {
        beast::error_code ec;
        const std::size_t bytes = Read(parser, ec);
        if (ec && ec != http::error::need_buffer)
            throw boost::system::system_error(ec);
        return bytes;
    }

    void HttpClient::Connect(std::string_view host, std::string_view port)
    {
        beast::error_code ec;
        Connect(host, port, ec);
        if (ec)
            throw boost::system::system_error(ec);
    }

    void HttpClient::Connect(const tcp::resolver::results_type &endpoints)
    {
        beast::error_code ec;
        Connect(endpoints, ec);
        if (ec)
            throw boost::system::system_error(ec);
    }
#endif
}
