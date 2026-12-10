#ifndef HTTPCLIENT_H
#define HTTPCLIENT_H
//---------------------------------------------------------------------------------------

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include <boost/config.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/system/error_code.hpp>
//---------------------------------------------------------------------------------------

// Boost.Beast forward declarations. Your own code needs the full Beast headers
// to build requests and parsers; this header does not.
namespace boost::beast::http
{
    template<bool isRequest> class basic_parser;
    class message_generator;

    struct buffer_body;
    template<class Allocator> class basic_fields;
    template<bool isRequest, class Body, class Fields> class serializer;
}

namespace Stream::Http
{
    enum class ProtocolType { http, https };

    struct Endpoint
    {
        std::uint16_t port{};
        std::string host;
    };

    struct ConnectedEndpoints
    {
        Endpoint local;
        Endpoint remote;
    };

    /// A value of zero means "no limit".
    struct Timeouts
    {
        std::chrono::milliseconds connect  {10000}; ///< TCP connect + TLS handshake (total)
        std::chrono::milliseconds write    {30000}; ///< Whole message with Write(message_generator); inactivity per step when streaming
        std::chrono::milliseconds read     {30000}; ///< Maximum inactivity while reading
        std::chrono::milliseconds shutdown {2000 }; ///< TLS shutdown in Close()
    };

    /// Serializer for streaming uploads: the same type as
    /// boost::beast::http::request_serializer<boost::beast::http::buffer_body>.
    using StreamingRequest = boost::beast::http::serializer<true, boost::beast::http::buffer_body, boost::beast::http::basic_fields<std::allocator<char>>>;

    /// Opaque Class
    class HttpStream;

    /// Blocking HTTP/HTTPS client built on Boost.Beast.
    ///
    /// Connection state and errors:
    ///  - If Connect, Write or Read fail, check IsConnected() again and reconnect if it
    ///    returns false.
    ///  - IsConnected() == true does not guarantee that the server is still there;
    ///    it only means that no failure has been detected.
    ///  - HTTP status codes (429, 500, etc.) are not client errors.
    ///  - On every retry use a new parser and rebuild the request.
    ///
    /// Thread-safe: Yes, but use each instance from one thread at a time.
    ///
    /// Timeouts do not cover the DNS resolution done by Connect(host, port), which is up
    /// to the operating system. To control it, resolve on your own and use
    /// Connect(endpoints).
    ///
    /// TLS certificates (https):
    /// The server certificate must be trusted and must match the host name or IP address
    /// given to Connect. Trusted roots come from:
    ///  - Linux: the OpenSSL default paths.
    ///  - Windows: the system ROOT store. It requires building with OpenSSL 3.2 or later;
    ///    with an older OpenSSL only the default paths and SetCaFile are used.
    ///  - macOS: EXPERIMENTAL AND UNTESTED. The system root certificates are loaded into
    ///    OpenSSL. The trust settings configured in Keychain Access (such as "Never Trust")
    ///    are NOT applied. Your program must be linked with the Security and CoreFoundation
    ///    frameworks: "-framework Security -framework CoreFoundation", or in CMake
    ///    target_link_libraries(app PRIVATE "-framework Security" "-framework CoreFoundation").
    ///  - Any platform: SetCaFile adds your own CA file, which is also the way to use a
    ///    corporate or private CA.
    /// If the TLS handshake ends in a timeout with OpenSSL 3.5 or later, see SetTlsGroups.
    class HttpClient
    {
    private:

        std::unique_ptr<HttpStream> pimpl;

    public:

        HttpClient(HttpClient&& other) noexcept;
        HttpClient& operator=(HttpClient&& other) noexcept;

        HttpClient(const HttpClient&)            = delete;
        HttpClient& operator=(const HttpClient&) = delete;

        /// If 'throws' is false, a construction failure is reported by the
        /// error code of the first operation.
        explicit HttpClient(ProtocolType protocol, bool throws = false);
        ~HttpClient();

        /// Takes effect on the next operation. If not set then use Timeouts struct defaults.
        void SetTimeouts(const Timeouts &timeouts) noexcept;

        /// Additional PEM file with trusted CAs (https only).
        /// Takes effect on the next Connect() that opens a connection.
        void SetCaFile(std::string path) noexcept;

        /// Key-exchange groups offered in the TLS handshake, in OpenSSL syntax, for example
        /// "X25519:P-256". Empty (the default) keeps the OpenSSL defaults. Only the key
        /// exchange changes: not the data encryption nor the certificate verification.
        /// OpenSSL 3.5 and later offer a post-quantum hybrid group by default. Some servers
        /// and network devices do not handle the larger first message of the handshake, and
        /// the connection ends in a timeout. If that happens, try SetTlsGroups("X25519:P-256").
        /// Takes effect on the next Connect() that opens a connection. An invalid list makes
        /// Connect() fail with asio::error::invalid_argument. Ignored with http.
        void SetTlsGroups(std::string groups) noexcept;

        // --- Versions that report errors through an error code ---

        bool IsConnected() const noexcept;

        /// Orderly close; with https it also sends the TLS close_notify (bounded by
        /// Timeouts::shutdown). The connection is released even if 'ec' reports an error.
        /// If you do not call it, the destructor does the same close, and so does the move
        /// assignment with the connection it replaces, but always with a limit of 2 seconds
        /// (Timeouts::shutdown is not used there), so they can block for up to that long.
        void Close(boost::system::error_code &ec);

        ConnectedEndpoints GetEndpoints(boost::system::error_code &ec);

        /// Streaming upload, step 1: sends only the header. Build the request with
        /// http::buffer_body, set request.body().data = nullptr and request.body().more = true,
        /// and add either "Transfer-Encoding: chunked" or a "Content-Length".
        std::size_t WriteHeader(StreamingRequest &serializer, boost::system::error_code &ec);

        /// Streaming upload, step 2: sends what is in request.body().data / size.
        /// Returns http::error::need_buffer once your buffer has been sent and the body is
        /// not complete: it is not a failure and the connection stays open. Set the next
        /// data, size and more = true and call again. To finish, set data = nullptr and
        /// more = false. Loop with while (!serializer.is_done()).
        /// The write timeout applies to each step. If Write fails the connection is closed:
        /// the upload must start again with a new request and serializer.
        std::size_t Write(StreamingRequest &serializer, boost::system::error_code &ec);

        /// Sends the complete message.
        std::size_t Write(boost::beast::http::message_generator&& msg, boost::system::error_code& ec);

        /// With string_body or file_body, one call reads the whole response.
        ///
        /// With buffer_body it returns http::error::need_buffer when your buffer is full:
        /// it is not a failure and the connection stays open. Consume the data, point
        /// body().data and body().size at your buffer again and call Read again, until
        /// parser.is_done(). If you do not reapoint the buffer, it keeps returning need_buffer.
        ///
        /// If you abandon a response halfway, call Close() before reusing the client.
        std::size_t Read(boost::beast::http::basic_parser<false> &parser, boost::system::error_code &ec);

        /// If already connected to the same host and port, does nothing.
        /// If connected somewhere else, fails with asio::error::already_connected
        /// and the current connection is left untouched.
        void Connect(std::string_view host, std::string_view port, boost::system::error_code &ec);
        void Connect(const boost::asio::ip::tcp::resolver::results_type &endpoints, boost::system::error_code &ec);

        // --- Versions that throw boost::system::system_error ---
        // Read(parser) and Write(serializer) do not throw for http::error::need_buffer:
        // check parser.is_done() or serializer.is_done() instead.
    #ifndef BOOST_NO_EXCEPTIONS
        void Close();
        ConnectedEndpoints GetEndpoints();
        std::size_t WriteHeader(StreamingRequest &serializer);
        std::size_t Write(StreamingRequest &serializer);
        std::size_t Write(boost::beast::http::message_generator&& msg);
        std::size_t Read(boost::beast::http::basic_parser<false> &parser);
        void Connect(std::string_view host, std::string_view port);
        void Connect(const boost::asio::ip::tcp::resolver::results_type &endpoints);
    #endif
    };
}
//---------------------------------------------------------------------------------------
#endif
