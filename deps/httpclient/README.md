[English](README.md) | [Español](README.es.md)

---

# AUTHOR

**Juan Carlos García Vázquez**

+   Date: December 07, 2026.
+ E-Mail: gavajc@gmail.com

# HttpClient

A small, blocking HTTP/HTTPS client for C++17 built on [Boost.Beast](https://www.boost.org/doc/libs/release/libs/beast/).

You get a plain synchronous API (`Connect`, `Write`, `Read`, `Close`) with real timeouts, proper TLS certificate verification, and a clear rule for what to do when a connection fails. Requests and responses are the standard Beast types, so there is nothing new to learn for them.

---

## 📁 Project Structure

```text
httpclient/
├── include/
│   ├── httpclient.h   # The header file of the httpclient with the public declarations
├── src/
│   └── httpclient.cpp # The source file with all http(s) transport layer implementation.
├── test/
│   └── testclient.cpp # The source code for the offline/online tests.
├── Makefile
├── LICENSE
├── README.md
└── README.es.md
```

---

## Features

- **Blocking API with real timeouts.** Connect, write, read and TLS shutdown each have their own limit. Internally it uses Asio's asynchronous operations with a private `io_context`, but nothing of that is visible to you.
- **HTTP and HTTPS** through the same class (`ProtocolType::http` / `ProtocolType::https`).
- **Certificate verification that checks the host.** The certificate must be trusted *and* must match the host name (or the IP address) you connected to. SNI is sent for DNS names.
- **System trust store** on Linux (OpenSSL default paths) and Windows (OpenSSL 3.2 or later), plus `SetCaFile` for private or corporate CAs. macOS support is experimental (see below).
- **Streaming in both directions.** Read big responses with `buffer_body`, and upload with chunked transfer encoding without having the whole body in memory.
- **Error codes or exceptions.** Every operation has an `error_code` version and, unless `BOOST_NO_EXCEPTIONS` is defined, a throwing version.
- **Small header.** Beast types are forward declared, so `httpclient.h` does not pull the Beast headers into every file that includes it. The implementation is hidden behind a pimpl.
- **Move-only**, one connection per instance.

## Requirements

| Component | Version |
|-----------|---------|
| C++ standard | C++17 |
| Boost | 1.82 or later (header-only use; tested with 1.82 and 1.92) |
| OpenSSL | 3.x or 4.x |

Platforms tested so far: Windows 10 with Visual Studio 2022 and with MSYS2 UCRT64 (GCC). Linux and macOS are described under [Status](#status).

## Building

The library is two files: `httpclient.h` and `httpclient.cpp`. Add them to your project and link against OpenSSL.

A `Makefile` is included for GCC/Clang, with these targets:

```
make            # Build static library(libhttpclient.a), test binary, and run offline & online tests (default)
make static     # Build only the static library
make compile    # Build static library and test binary without running tests
make tests      # Run offline and online tests (it uses a local server for offline)
make help       # Show make options

make clean
```

Variables you can override: `CXX`, `BOOST_INC`, `OPENSSL_INC`, `OPENSSL_LIB`.

Compiler notes:

- **MSVC:** compile `httpclient.cpp` with `/bigobj` (Beast and Asio generate very large object files).
- **MinGW:** add `-Wa,-mbig-obj`, and define `_WIN32_WINNT=0x0A00`. Link with `-lws2_32 -lmswsock -lcrypt32`. Use a real mingw-w64 toolchain (`g++ -dumpmachine` must print something like `x86_64-w64-mingw32`), not the MSYS/Cygwin compiler.
- **Linux:** link with `-pthread`.
- **macOS:** link with `-framework Security -framework CoreFoundation`.
- **Running on Windows outside the MSYS2 shell:** the executable needs its DLLs next to it (`ldd your.exe` shows which ones), or link statically.

## Usage

```cpp
#include "httpclient.h"

#include <boost/beast/http.hpp>
#include <iostream>

namespace http = boost::beast::http;
using namespace Stream::Http;

int main()
{
    HttpClient client(ProtocolType::https);
    boost::system::error_code ec;

    client.Connect("example.com", "443", ec);
    if (ec) { std::cerr << "connect: " << ec.message() << '\n'; return 1; }

    http::request<http::empty_body> request{http::verb::get, "/", 11};
    request.set(http::field::host, "example.com");
    request.set(http::field::user_agent, "my-app");

    client.Write(http::message_generator(std::move(request)), ec);
    if (ec) { std::cerr << "write: " << ec.message() << '\n'; return 1; }

    http::response_parser<http::string_body> parser;
    client.Read(parser, ec);
    if (ec) { std::cerr << "read: " << ec.message() << '\n'; return 1; }

    std::cout << parser.get().result_int() << '\n' << parser.get().body() << '\n';

    client.Close(ec);
}
```

If you prefer exceptions, call the versions without the `error_code` parameter; they throw `boost::system::system_error`.

### Timeouts

```cpp
Timeouts timeouts;
timeouts.connect  = std::chrono::seconds(5);    // TCP connect + TLS handshake, total
timeouts.read     = std::chrono::seconds(20);   // maximum inactivity while reading
timeouts.write    = std::chrono::seconds(20);
timeouts.shutdown = std::chrono::milliseconds(500);
client.SetTimeouts(timeouts);
```

A value of zero means "no limit". Reading uses an *inactivity* timeout: it is renewed every time data arrives, so a large download that keeps moving is not cut.

### Reading a large response

With `buffer_body`, `Read` returns `http::error::need_buffer` when your buffer is full. That is not a failure and the connection stays open: consume the data, point the buffer at free space again and call `Read` again until `parser.is_done()`.

```cpp
http::response_parser<http::buffer_body> parser;
char chunk[8192];

while (!parser.is_done())
{
    parser.get().body().data = chunk;
    parser.get().body().size = sizeof(chunk);

    client.Read(parser, ec);
    if (ec && ec != http::error::need_buffer) break;    // a real error

    std::size_t received = sizeof(chunk) - parser.get().body().size;
    // ... use chunk[0 .. received)
}
```

### Streaming upload (chunked)

```cpp
http::request<http::buffer_body> request{http::verb::post, "/upload", 11};
request.set(http::field::host, "example.com");
request.set(http::field::transfer_encoding, "chunked");
request.body().data = nullptr;
request.body().more = true;

StreamingRequest serializer(request);        // http::request_serializer<http::buffer_body>
client.WriteHeader(serializer, ec);

// for each piece of data you have:
request.body().data = piece;
request.body().size = piece_size;
request.body().more = true;
client.Write(serializer, ec);                // need_buffer means "piece sent, give me the next"

// to finish:
request.body().data = nullptr;
request.body().more = false;
client.Write(serializer, ec);                // loop while (!serializer.is_done())
```

`need_buffer` returned by `Write(StreamingRequest&)` is not a failure either. Any other error closes the connection and the upload has to start again with a new request and serializer.

## Connection and error handling

These are the rules the client follows, and what you can rely on:

- **Any error in `Connect`, `Write` or `Read` leaves the object clean:** the connection is closed and `IsConnected()` returns `false`. The only exception is `need_buffer`, which is not an error.
- **`IsConnected() == true` does not guarantee that the server is still there.** TCP cannot tell you that without sending something. It only means that no failure has been detected so far. A server that closed an idle keep-alive connection is discovered by the next `Write` or `Read`.
- **To retry, reconnect and start over** with a new parser and a rebuilt request. The client does not retry by itself, because only your code knows whether the request is safe to repeat.
- **HTTP status codes are not client errors.** A `500` or a `429` is a successful exchange; it is up to you what to do with it.
- `Connect` to the host you are already connected to does nothing. `Connect` to a different host fails with `already_connected`: call `Close` first.
- The response closes the connection when the server says so (`Connection: close`) or the protocol requires it.

## TLS

- The certificate chain is verified and the certificate must match the host. For DNS names, partial wildcards are not accepted. For IP addresses, the certificate must have an IP entry in its subject alternative names.
- **Linux:** the OpenSSL default paths are used.
- **Windows:** the system `ROOT` store is used. This needs OpenSSL 3.2 or later; with an older OpenSSL only the default paths and `SetCaFile` are available.
- **macOS (experimental, untested):** the system root certificates are loaded into OpenSSL. The trust settings from Keychain Access (such as "Never Trust") are **not** applied. Your program must link against the Security and CoreFoundation frameworks. Use `SetCaFile` if you need something more precise.
- **Private or corporate CAs:** `client.SetCaFile("/path/to/ca.pem")`.

### Handshake timeouts with OpenSSL 3.5 or later

OpenSSL 3.5 and later offer a post-quantum hybrid key exchange group by default, which makes the first handshake message larger. Some servers and network devices do not handle it, and the connection ends in a timeout. If that happens, offer only classic groups:

```cpp
client.SetTlsGroups("X25519:P-256");
```

This changes only the key exchange; the certificate verification and the data encryption are not affected.

## Limitations

- **Thread-safe.** For it you must use each instance from one thread at a time. Use one instance per thread or per connection.
- **DNS is not covered by the timeouts.** `Connect(host, port)` resolves the name with a synchronous call, whose duration is up to the operating system. If you need to control it, resolve the name yourself and use `Connect(endpoints, ec)`.
- **One request at a time** per connection (no pipelining, no HTTP/2).
- **Exceptions disabled:** with `BOOST_NO_EXCEPTIONS`, the error code API works, but your program has to provide `boost::throw_exception` as Boost requires. This mode is not promised for the first release.
- No cookies, redirects, proxies or automatic decompression. It is a transport layer, not a full-featured client.

## Status

| Platform | State |
|----------|-------|
| Windows 10, Visual Studio 2022 (Boost 1.82, OpenSSL 3.6.3) | Builds, all tests pass |
| Windows 10, MSYS2 UCRT64 (GCC, Boost 1.92, OpenSSL 4.1) | Builds, all tests pass |
| Linux (GCC, Boost 1.83, OpenSSL 3.0.13) | Builds, all tests pass |
| macOS | Not tested; root certificate loading is experimental |

Reports from other platforms are welcome.

## Tests

`make tests` First test local so starts a local server inside the test program and checks, among other things: read timeouts, reconnection after a failure, the connection rules, streaming of `buffer_body`, chunked upload, and TLS with generated certificates (valid for an IP address, valid for a DNS name, wrong host and untrusted certificate must be rejected). After local test finished then adds checks against real servers on the internet and needs network access.

## License

This project is distributed under the **MIT License**. See the [LICENSE](LICENSE) file for more details.
