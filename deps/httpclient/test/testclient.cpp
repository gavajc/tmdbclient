// Local failure cases and TLS checks with generated certificates.
// Run with "--online" to also check certificate validation against public hosts.
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <chrono>

#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>

#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>

#include "httpclient.h"

namespace beast = boost::beast;
namespace http  = beast::http;
namespace net   = boost::asio;
namespace ssl   = net::ssl;
using     tcp   = net::ip::tcp;
using Stream::Http::HttpClient;
using Stream::Http::ProtocolType;

static int failures = 0;

#define CHECK(x) do { if (!(x)) { ++failures; \
    std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; } } while (false)

struct LocalServer
{
    net::io_context ioc;
    tcp::acceptor acceptor{ ioc, tcp::endpoint(net::ip::make_address("127.0.0.1"), 0) };

    std::string Port() { return std::to_string(acceptor.local_endpoint().port()); }

    // Serves exactly one connection; the socket closes when 'handler' returns
    template<class Handler>
    std::thread Serve(Handler handler)
    {
        return std::thread([this, handler] {
            tcp::socket socket(ioc);
            acceptor.accept(socket);
            handler(socket);
        });
    }

    // Wakes up a thread still waiting in accept(), so that join() cannot block forever
    void Wake()
    {
        beast::error_code ec;
        tcp::socket socket(ioc);
        socket.connect(acceptor.local_endpoint(), ec);
    }
};

static void Reply(tcp::socket &socket, std::string body, bool keepAlive)
{
    beast::flat_buffer buffer;
    beast::error_code ec;
    http::request<http::string_body> request;
    http::read(socket, buffer, request, ec);

    http::response<http::string_body> response{ http::status::ok, 11 };
    response.keep_alive(keepAlive);
    response.body() = std::move(body);
    response.prepare_payload();
    http::write(socket, response, ec);
}

static http::message_generator MakeRequest()
{
    http::request<http::empty_body> request{ http::verb::get, "/", 11 };
    request.set(http::field::host, "127.0.0.1");
    return http::message_generator{ std::move(request) };
}

static beast::error_code Get(HttpClient &client)
{
    beast::error_code ec;
    client.Write(MakeRequest(), ec);
    if (ec)
        return ec;

    http::response_parser<http::string_body> parser;
    client.Read(parser, ec);
    return ec;
}

// The handshake was rejected because of the certificate, not because of a timeout or a network error
static bool IsCertificateError(const beast::error_code &ec)
{
    return ec.category() == net::error::get_ssl_category() &&
           ec.message().find("certificate verify failed") != std::string::npos;
}

/*******************************************************************************
*                               PLAIN HTTP                                     *
*******************************************************************************/

static void TestReadTimeout()
{
    LocalServer server;
    auto thread = server.Serve([](tcp::socket &socket) {
        char data[1024];
        beast::error_code ec;
        while (!ec)                       // Reads but never answers
            socket.read_some(net::buffer(data), ec);
    });

    HttpClient client(ProtocolType::http);
    Stream::Http::Timeouts timeouts;
    timeouts.read = std::chrono::milliseconds(500);
    client.SetTimeouts(timeouts);

    beast::error_code ec;
    client.Connect("127.0.0.1", server.Port(), ec);
    CHECK(!ec);
    CHECK(Get(client) == beast::error::timeout);
    CHECK(!client.IsConnected());
    thread.join();
}

static void TestReconnect()
{
    LocalServer server;
    const auto handler = [](tcp::socket &socket) { Reply(socket, "ok", true); };
    auto first = server.Serve(handler);

    HttpClient client(ProtocolType::http);
    beast::error_code ec;
    client.Connect("127.0.0.1", server.Port(), ec);
    CHECK(!ec);
    CHECK(!Get(client));
    first.join();                         // The server has closed the connection

    CHECK(client.IsConnected());          // Not detected yet
    CHECK(Get(client));                   // The failure shows up on use
    CHECK(!client.IsConnected());

    auto second = server.Serve(handler);
    client.Connect("127.0.0.1", server.Port(), ec);
    CHECK(!ec);
    CHECK(!Get(client));
    second.join();
}

static void TestConnectRulesAndConnectionClose()
{
    LocalServer server;
    auto thread = server.Serve([](tcp::socket &socket) { Reply(socket, "bye", false); });

    HttpClient client(ProtocolType::http);
    beast::error_code ec;
    client.Connect("127.0.0.1", server.Port(), ec);
    CHECK(!ec);
    client.Connect("127.0.0.1", server.Port(), ec);
    CHECK(!ec);                           // Same destination: no-op
    client.Connect("example.com", "80", ec);
    CHECK(ec == net::error::already_connected);
    CHECK(client.IsConnected());

    CHECK(!Get(client));                  // Valid response...
    CHECK(!client.IsConnected());         // ...but the server does not keep alive
    thread.join();
}

static void TestStreaming()
{
    LocalServer server;
    auto thread = server.Serve([](tcp::socket &socket) { Reply(socket, std::string(20000, 'x'), true); });

    HttpClient client(ProtocolType::http);
    beast::error_code ec;
    client.Connect("127.0.0.1", server.Port(), ec);
    client.Write(MakeRequest(), ec);
    CHECK(!ec);

    http::response_parser<http::buffer_body> parser;
    char chunk[1024];
    std::size_t total = 0;
    std::size_t rounds = 0;

    while (!parser.is_done())
    {
        parser.get().body().data = chunk;
        parser.get().body().size = sizeof(chunk);

        client.Read(parser, ec);
        if (ec && ec != http::error::need_buffer)
            break;                            // Real failure

        total += sizeof(chunk) - parser.get().body().size;
        ++rounds;
    }

    CHECK(!ec || ec == http::error::need_buffer);
    CHECK(rounds > 1);                        // The buffer filled up several times
    CHECK(total == 20000);
    CHECK(client.IsConnected());              // need_buffer did not close the connection
    thread.join();
}

static void TestChunkedUpload()
{
    LocalServer server;
    std::string received;

    auto thread = server.Serve([&received](tcp::socket &socket) {
        beast::flat_buffer buffer;
        beast::error_code ec;
        http::request<http::string_body> request;
        http::read(socket, buffer, request, ec);   // Beast decodes the chunks
        if (!ec)
            received = request.body();

        http::response<http::string_body> response{ http::status::ok, 11 };
        response.keep_alive(true);
        response.body() = "stored";
        response.prepare_payload();
        http::write(socket, response, ec);
    });

    HttpClient client(ProtocolType::http);
    beast::error_code ec;
    client.Connect("127.0.0.1", server.Port(), ec);
    CHECK(!ec);

    http::request<http::buffer_body> request{ http::verb::post, "/upload", 11 };
    request.set(http::field::host, "127.0.0.1");
    request.set(http::field::transfer_encoding, "chunked");
    request.body().data = nullptr;
    request.body().more = true;               // Otherwise is_done() is true after the header

    http::request_serializer<http::buffer_body> serializer{ request };
    client.WriteHeader(serializer, ec);
    CHECK(!ec);

    std::string payload(10000, 'a');          // Sent in four steps
    std::size_t sent = 0;

    while (!ec && !serializer.is_done())
    {
        const std::size_t n = std::min<std::size_t>(3000, payload.size() - sent);
        if (n > 0)
        {
            request.body().data = &payload[sent];
            request.body().size = n;
            request.body().more = true;
            sent += n;
        }
        else
        {
            request.body().data = nullptr;
            request.body().more = false;      // End of the body
        }

        client.Write(serializer, ec);
        if (ec == http::error::need_buffer)
            ec = {};                          // Consumed our buffer, not a failure
    }

    CHECK(!ec);
    CHECK(client.IsConnected());

    http::response_parser<http::string_body> response;
    client.Read(response, ec);
    CHECK(!ec);
    CHECK(response.get().body() == "stored");

    thread.join();
    CHECK(received == payload);
}

/*******************************************************************************
*                    TLS WITH GENERATED CERTIFICATES (OpenSSL 3)               *
*******************************************************************************/

static std::string BioToString(BIO *bio)
{
    char *data = nullptr;
    const long size = BIO_get_mem_data(bio, &data);
    return std::string(data, static_cast<std::size_t>(size));
}

// Self-signed certificate valid for one day. 'san' is an OpenSSL subjectAltName value,
// for example "IP:127.0.0.1" or "DNS:localhost".
static bool MakeCertificate(const char *san, std::string &certPem, std::string &keyPem)
{
    EVP_PKEY *key = EVP_PKEY_Q_keygen(nullptr, nullptr, "EC", "P-256");
    X509 *cert = X509_new();
    BIO *certBio = BIO_new(BIO_s_mem());
    BIO *keyBio = BIO_new(BIO_s_mem());
    bool ok = key && cert && certBio && keyBio;

    if (ok)
    {
        X509_set_version(cert, 2);                                   // v3
        ASN1_INTEGER_set(X509_get_serialNumber(cert), 1);
        X509_gmtime_adj(X509_getm_notBefore(cert), -60);
        X509_gmtime_adj(X509_getm_notAfter(cert), 24 * 3600);
        ok = X509_set_pubkey(cert, key) == 1;
    }

    if (ok)
    {
        // X509_get_subject_name returns const in OpenSSL 4, so the name is built apart
        X509_NAME *name = X509_NAME_new();
        ok = name &&
             X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC,
                 reinterpret_cast<const unsigned char *>("httpclient test"), -1, -1, 0) == 1 &&
             X509_set_subject_name(cert, name) == 1 &&
             X509_set_issuer_name(cert, name) == 1;
        X509_NAME_free(name);
    }

    if (ok)
    {
        X509V3_CTX context;
        X509V3_set_ctx(&context, cert, cert, nullptr, nullptr, 0);
        X509_EXTENSION *extension = X509V3_EXT_conf_nid(nullptr, &context, NID_subject_alt_name, san);
        ok = extension && X509_add_ext(cert, extension, -1) == 1;
        X509_EXTENSION_free(extension);
    }

    ok = ok && X509_sign(cert, key, EVP_sha256()) > 0 &&
         PEM_write_bio_X509(certBio, cert) == 1 &&
         PEM_write_bio_PrivateKey(keyBio, key, nullptr, nullptr, 0, nullptr, nullptr) == 1;

    if (ok)
    {
        certPem = BioToString(certBio);
        keyPem = BioToString(keyBio);
    }

    BIO_free(certBio);
    BIO_free(keyBio);
    X509_free(cert);
    EVP_PKEY_free(key);
    return ok;
}

// Serves one HTTPS request with the given certificate
static std::thread ServeTls(LocalServer &server, std::string certPem, std::string keyPem)
{
    return server.Serve([certPem, keyPem](tcp::socket &socket) {
        ssl::context context(ssl::context::tls_server);
        beast::error_code ec;
        context.use_certificate_chain(net::buffer(certPem), ec);
        context.use_private_key(net::buffer(keyPem), ssl::context::pem, ec);
        if (ec)
            return;

        ssl::stream<tcp::socket&> tls(socket, context);
        tls.handshake(ssl::stream_base::server, ec);
        if (ec)
            return;                           // The client rejected the certificate

        beast::flat_buffer buffer;
        http::request<http::string_body> request;
        http::read(tls, buffer, request, ec);

        http::response<http::string_body> response{ http::status::ok, 11 };
        response.keep_alive(false);
        response.body() = "secure";
        response.prepare_payload();
        http::write(tls, response, ec);
    });
}

static void TestTls(const char *label, const char *san, const char *connectHost,
                    bool trustCertificate, bool mustConnect)
{
    std::string certPem, keyPem;
    if (!MakeCertificate(san, certPem, keyPem))
    {
        ++failures;
        std::cerr << "FAIL: could not create the certificate for '" << label << "'\n";
        return;
    }

    LocalServer server;
    std::thread thread = ServeTls(server, certPem, keyPem);

    const char *caPath = "httpclient_test_ca.pem";
    HttpClient client(ProtocolType::https);
    if (trustCertificate)
    {
        std::ofstream(caPath) << certPem;
        client.SetCaFile(caPath);
    }

    beast::error_code ec;
    client.Connect(connectHost, server.Port(), ec);
    if (!ec)
        ec = Get(client);

    std::cout << label << ": " << (ec ? ec.message() : "ok") << '\n';

    if (mustConnect)
        CHECK(!ec);
    else
        CHECK(IsCertificateError(ec));      // Rejected because of the certificate, nothing else
    CHECK(!client.IsConnected());           // Failure, or the server closed after answering

    server.Wake();
    thread.join();
    std::remove(caPath);
}

// Completes the handshake and waits for the client to go away. It records whether the client
// closed with a TLS close_notify (an abrupt close gives stream_truncated). With 'answerShutdown'
// false it never completes the TLS shutdown, and keeps the connection open for a while.
static std::thread ServeUntilClosed(LocalServer &server, std::string certPem, std::string keyPem,
                                    bool answerShutdown, std::atomic<bool> &cleanClose)
{
    return server.Serve([certPem, keyPem, answerShutdown, &cleanClose](tcp::socket &socket) {
        ssl::context context(ssl::context::tls_server);
        beast::error_code ec;
        context.use_certificate_chain(net::buffer(certPem), ec);
        context.use_private_key(net::buffer(keyPem), ssl::context::pem, ec);
        if (ec)
            return;

        ssl::stream<tcp::socket&> tls(socket, context);
        tls.handshake(ssl::stream_base::server, ec);
        if (ec)
            return;

        char data[16];
        while (!ec)
            tls.read_some(net::buffer(data), ec);      // The client sends nothing
        cleanClose = (ec == net::error::eof);

        if (answerShutdown)
            tls.shutdown(ec);
        else
            std::this_thread::sleep_for(std::chrono::milliseconds(3500));
    });
}

// A client that is destroyed, or replaced by a move assignment, without Close() must still
// end the connection in an orderly way, within a fixed 2 seconds
static void TestCloseOnDestruction()
{
    std::string certPem, keyPem;
    if (!MakeCertificate("IP:127.0.0.1", certPem, keyPem))
    {
        ++failures;
        std::cerr << "FAIL: could not create the certificate for the close tests\n";
        return;
    }

    const char *caPath = "httpclient_test_ca.pem";
    std::ofstream(caPath) << certPem;

    auto connect = [&](HttpClient &client, LocalServer &server) {
        client.SetCaFile(caPath);
        beast::error_code ec;
        client.Connect("127.0.0.1", server.Port(), ec);
        CHECK(!ec);
    };

    {   // Destructor
        LocalServer server;
        std::atomic<bool> cleanClose{ false };
        std::thread thread = ServeUntilClosed(server, certPem, keyPem, true, cleanClose);
        {
            HttpClient client(ProtocolType::https);
            connect(client, server);
        }
        thread.join();
        CHECK(cleanClose);
    }

    {   // Move assignment closes the connection it replaces
        LocalServer server;
        std::atomic<bool> cleanClose{ false };
        std::thread thread = ServeUntilClosed(server, certPem, keyPem, true, cleanClose);

        HttpClient client(ProtocolType::https);
        connect(client, server);
        client = HttpClient(ProtocolType::https);
        thread.join();
        CHECK(cleanClose);
    }

    {   // The server never answers the shutdown: the limit is 2 seconds even with "no limit" configured
        LocalServer server;
        std::atomic<bool> cleanClose{ false };
        std::thread thread = ServeUntilClosed(server, certPem, keyPem, false, cleanClose);

        const auto start = std::chrono::steady_clock::now();
        {
            HttpClient client(ProtocolType::https);
            Stream::Http::Timeouts timeouts;
            timeouts.shutdown = std::chrono::milliseconds(0);
            client.SetTimeouts(timeouts);
            connect(client, server);
        }
        const auto elapsed = std::chrono::steady_clock::now() - start;

        CHECK(elapsed >= std::chrono::milliseconds(1900));
        CHECK(elapsed < std::chrono::milliseconds(3000));
        thread.join();
        CHECK(cleanClose);
    }

    std::remove(caPath);
}

static void TestInvalidGroups()
{
    HttpClient client(ProtocolType::https);
    client.SetTlsGroups("not-a-group");

    beast::error_code ec;
    client.Connect("127.0.0.1", "9", ec);   // Fails while building the TLS context, before any network use
    CHECK(ec == net::error::invalid_argument);
    CHECK(!client.IsConnected());
}

/*******************************************************************************
*                           PUBLIC HOSTS (--online)                            *
*******************************************************************************/

static void TestOnline(const char *host, bool mustConnect, const char *tlsGroups)
{
    HttpClient client(ProtocolType::https);
    client.SetTlsGroups(tlsGroups);

    beast::error_code ec;
    client.Connect(host, "443", ec);
    std::cout << host << ": " << (ec ? ec.message() : "connected") << '\n';

    if (mustConnect)
    {
        CHECK(!ec);
        CHECK(client.IsConnected());
    }
    else
    {
        CHECK(IsCertificateError(ec));      // A timeout is not a valid rejection
        CHECK(!client.IsConnected());
    }
}

int main(int argc, char **argv)
{
    TestReadTimeout();
    TestReconnect();
    TestConnectRulesAndConnectionClose();
    TestStreaming();
    TestChunkedUpload();

    TestTls("IP address in the certificate", "IP:127.0.0.1", "127.0.0.1", true, true);
    TestTls("DNS name in the certificate", "DNS:localhost", "localhost", true, true);
    TestTls("certificate for another name", "DNS:other.example", "127.0.0.1", true, false);
    TestTls("certificate not trusted", "IP:127.0.0.1", "127.0.0.1", false, false);
    TestInvalidGroups();
    TestCloseOnDestruction();

    if (argc > 1 && std::string(argv[1]) == "--online")
    {
        TestOnline("www.google.com", true, "");           // OpenSSL defaults
        // Some servers hang with the post-quantum group of OpenSSL 3.5+: see SetTlsGroups
        TestOnline("wrong.host.badssl.com", false, "X25519:P-256");
        TestOnline("expired.badssl.com", false, "X25519:P-256");
    }

    std::cout << (failures ? "FAILED" : "OK") << '\n';
    return failures ? 1 : 0;
}
