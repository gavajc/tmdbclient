[English](README.md) | [Español](README.es.md)

---

# AUTHOR

**Juan Carlos García Vázquez**

+ Date: 2026-12-09
+ E-Mail: gavajc@gmail.com

---

# tmdbclient

[Español](README.es.md) | **English**

A modern, high-performance **C++17** client library for [The Movie Database (TMDB) API v3](https://themoviedb.org), built on top of **Boost** (`Beast`, `Asio`, `JSON`, `URL`) and **OpenSSL**.

Designed for multi-threaded applications, `tmdbclient` provides persistent HTTPS connection pooling, asynchronous TTL-cached DNS resolution, automatic exponential backoff with full jitter for rate limits, strongly-typed JSON mapping, and direct binary image streaming to memory or disk.

---

## Features

* **Persistent HTTPS Connection Pooling (`TmdbPoolExecutor`)**: Maintains separate, configurable connection pools for the API endpoint (`api.themoviedb.org`) and the image CDN endpoint (`image.tmdb.org`), automatically reloading the image pool if TMDB's configuration changes.
* **Thread-Safe DNS Cache with Timeout (`TmdbDNSResolver`)**: Resolves hostnames asynchronously with a configurable TTL (default: 300s) and prevents thundering-herd lookups when multiple threads request the same host simultaneously.
* **Smart Retry Policy (`TmdbRetryPolicy`)**: Handles transient network errors, `5xx` server errors, and `429 Too Many Requests` / `503 Service Unavailable` responses using **Exponential Backoff + Full Jitter**, honoring TMDB's `Retry-After` HTTP header (both integer seconds and HTTP-date formats).
* **Zero-Boilerplate JSON Mapping**: Uses `Boost.JSON` (`tag_invoke`) to deserialize TMDB payloads into clean C++17 structs (`TmdbMovieDetail`, `TmdbTvShowDetail`, `TmdbPersonDetail`, `TmdbSeasonDetail`, `TmdbEpisodeDetail`, `TmdbAggregateCredits`, etc.).
* **Flexible Image Downloads**: Download backdrops, logos, posters, profiles, and stills either into a memory buffer (`std::vector<std::byte>`) with format detection (`JPEG`, `PNG`, `SVG`) or directly to disk via `boost::beast::http::file_body`. Automatically selects the closest available image size if the requested profile is unavailable.
* **Multi-Language & Fallback Support**: Built-in IETF language tags (`en-US`, `es-MX`, `es-ES`, `pt-BR`, `fr-FR`, `ja-JP`, etc.) with automatic fallback language resolution for localized metadata, image galleries, and official trailers.
* **Exception-Free Error Reporting**: Operations return `TmdbResult` wrapping `ExecErr::SEECode`, providing structured error codes, error families (`http.error.code`, `http.response.error`, `logic.error`, `stdlib.error`), and detailed messages.

---

## Project Structure

```text
tmdbclient/
+-- .gitignore
+-- LICENSE
+-- Makefile                  # Cross-platform build script (Linux / macOS / MSYS2-UCRT64)
+-- README.md                 # English documentation
+-- README.es.md              # Spanish documentation
+-- deps/                     # External dependencies managed via git subtree
¦   +-- httpclient/           # Blocking HTTP/HTTPS client over Boost.Beast & OpenSSL
¦   +-- hutils/               # String, error-code, and Boost.JSON helper utilities
+-- include/                  # Public library headers
¦   +-- tmdbclient.hpp        # Main template client facade (TmdbClient<TExecutor>)
¦   +-- tmdbdefs.hpp          # Enums, options, image profiles, and result types
¦   +-- tmdbexport.h          # Shared/static symbol visibility macros (TMDB_API)
¦   +-- tmdbmap.h             # Data structures mapped from TMDB JSON responses
¦   +-- tmdbpoolexecutor.h    # Connection-pooled HTTPS executor (PIMPL)
¦   +-- tmdbutils.hpp         # Language, profile, and retry/jitter utilities
+-- msvc/                     # Visual Studio 2022 solution and project files
¦   +-- Directory.Build.props # Centralized Boost & OpenSSL paths and compiler settings
¦   +-- tmdbclient.sln
¦   +-- tmdbclient/           # Library project (DLL / Static Lib)
¦   +-- unittest/             # Offline unit tests project
¦   +-- inttest/              # Live integration tests project
+-- src/                      # Internal implementation files
¦   +-- tmdbdnsresolver.hpp   # Thread-safe TTL DNS resolver
¦   +-- tmdbmapinvoke.cpp     # Boost.JSON tag_invoke implementations
¦   +-- tmdbmapinvoke.h       # Boost.JSON tag_invoke declarations
¦   +-- tmdbpoolexecutor.cpp  # Connection pool & request execution implementation
¦   +-- tmdbrequest.hpp       # HTTP request builders
¦   +-- tmdbresponse.hpp      # HTTP response parsers & error extractors
+-- tests/
    +-- integration/
    ¦   +-- inttest.cpp       # Live TMDB API integration tests
    +-- unit/
        +-- unittest.cpp      # Offline unit tests
        +-- unittestdata.hpp  # Mock JSON fixtures
```

---

## Requirements & Dependencies

* **Compiler**: C++17 compliant compiler (`GCC >= 9`, `Clang >= 10`, or `MSVC v143` / Visual Studio 2022).
* **Boost (`>= 1.80`)**:
  * Header-only: `Boost.Beast`, `Boost.Asio`
  * Compiled libraries: `Boost.JSON` (`boost_json`), `Boost.URL` (`boost_url`)
* **OpenSSL (`>= 1.1.1`, `3.2+` recommended on Windows)**: `libssl` and `libcrypto`.
  * *Windows Note*: Building with OpenSSL 3.2+ enables automatic loading of the Windows system ROOT certificate store (`org.openssl.winstore:`).
  * *macOS Note*: Link against `-framework Security -framework CoreFoundation` (handled automatically by the `Makefile`).
* **Bundled Dependencies (`deps/`)**:
  * [`hutils`](https://github.com): Header-only string, JSON, and error utilities.
  * [`httpclient`](https://github.com): Lightweight HTTP/HTTPS client wrapper.

---

## Building & Installation

### Linux / macOS / MSYS2 (MinGW UCRT64) via `Makefile`

The root `Makefile` automatically detects your platform (`linux`, `macos`, or `windows` under MSYS2/MinGW) and builds both static (`libtmdbclient.a`) and shared (`libtmdbclient.so` / `.dylib` / `.dll`) libraries.

```bash
# Build both static and shared libraries (default)
make

# Build only static or only shared library
make static
make shared

# Build libraries along with unit and integration tests
make all

# Build and run offline unit tests
make check

# Install headers and libraries (default PREFIX=/usr/local)
sudo make install

# Clean build artifacts (build/, lib/, bin/)
make clean
```

#### Customizable `Makefile` Variables

You can override any of these variables via the command line (e.g., `make DEBUG=1 BOOST_DIR=/opt/boost/include`):

| Variable | Description | Default |
| :--- | :--- | :--- |
| `DEBUG` | Set to `1` for debug build (`-O0 -g` and `-d` Boost suffixes) | `0` |
| `CXX` | C++ compiler executable | `g++` |
| `BOOST_DIR` | Path to Boost headers | *(system default)* |
| `BOOST_LIB_DIR` | Path to compiled Boost libraries | *(system default)* |
| `BOOST_VERSION` | Boost version suffix (e.g., `1_82`) | *(empty)* |
| `GCC_VERSION` | GCC version tag for versioned Boost libs (e.g., `13`) | *(empty)* |
| `OPENSSL_DIR` | Path to OpenSSL headers | *(system default)* |
| `OPENSSL_LIB_DIR` | Path to OpenSSL libraries | *(system default)* |
| `PREFIX` | Installation directory for `make install` / `make uninstall` | `/usr/local` |

---

### Windows via Visual Studio 2022 (`msvc/tmdbclient.sln`)

1. **Configure Dependency Paths**: Open `msvc/Directory.Build.props` (or set matching environment variables) and verify the paths to your Boost and OpenSSL installations:
   ```xml
   <BOOST_DIR Condition="'\$(BOOST_DIR)' == ''">C:\Develop\boost_1_82_0</BOOST_DIR>
   <BOOST_LIB_DIR Condition="'\((BOOST_LIB_DIR)' == ''">\)(BOOST_DIR)\lib64-msvc-14.3</BOOST_LIB_DIR>
   <OPENSSL_DIR Condition="'\$(OPENSSL_DIR)' == ''">C:\Develop\vcpkg\installed\x64-windows</OPENSSL_DIR>
   ```
2. **Select Build Configuration**: Open `msvc/tmdbclient.sln` in Visual Studio 2022.
   > **Note:** Visual Studio selects **`Debug | x64`** by default when opening the solution. If you want a **Release** build or a **Static Library** build, manually switch the active configuration in the toolbar before building:
   * `Debug | x64` — Shared library (`tmdbclient.dll`) with debug symbols.
   * `Release | x64` — Optimized shared library (`tmdbclient.dll`).
   * `DebugStatic | x64` — Static library (`tmdbclient.lib`) with debug symbols.
   * `ReleaseStatic | x64` — Optimized static library (`tmdbclient.lib`).
3. **Consuming the Library**:
   * When linking against the **shared** library (`tmdbclient.dll`), no extra preprocessor macro is required (`TMDB_API` resolves to `__declspec(dllimport)`).
   * When linking against the **static** library (`tmdbclient.lib` / `libtmdbclient.a`), define `TMDB_STATIC_DEFINE` in your consumer project.

---

## Quick Start & Usage Examples

### 1. Initialize the Client

Instantiate `TmdbClient<TmdbPoolExecutor>` using your **TMDB API Read Access Token (Bearer Token)**. Upon construction, the client automatically fetches TMDB's `/3/configuration` endpoint to configure image base URLs and available sizes.

```cpp
#include <iostream>
#include "tmdbclient.hpp"
#include "tmdbpoolexecutor.h"

using namespace Tmdb::Api;

int main()
{
    const std::string bearerToken = "YOUR_TMDB_BEARER_TOKEN";

    // Configure connection pool sizes (API & Image CDN)
    TmdbPoolOptions poolOpts;
    poolOpts.apiPoolSize = 4;
    poolOpts.imgPoolSize = 2;

    // Configure timeouts and retry policy (optional)
    TmdbOptions opts;
    opts.timeouts.connectTimeout = std::chrono::milliseconds(10000);
    opts.timeouts.ioTimeout      = std::chrono::milliseconds(30000);
    opts.retries.maxRetries      = 3;

    try
    {
        TmdbClient<TmdbPoolExecutor> client(bearerToken, poolOpts, opts);
        std::cout << "Connected! Image endpoint: "
                  << client.GetTmdbConfig().images.baseEndpoint << "\n";
    }
    catch (const ExecErr::CEEException& ex)
    {
        std::cerr << "Initialization failed: " << ex.error() << "\n";
        return 1;
    }

    return 0;
}
```

### 2. Search Movies & Retrieve Full Details

```cpp
// Search for a movie by title and year
TmdbSearchOptions searchOpts;
searchOpts.year         = 1999;
searchOpts.language     = TmdbLanguage::es_MX;
searchOpts.maxPages     = 1;
searchOpts.adultContent = false;

std::vector<TmdbMovieResult> results;
if (TmdbResult res = client.SearchMovie("The Matrix", searchOpts, results); res)
{
    std::cerr << "Search error [" << res.error.name << ":" << res.error.code << "]: "
              << res.error.message << "\n";
}
else if (!results.empty())
{
    // Fetch complete movie details with credits, images, and videos
    TmdbMediaOptions mediaOpts;
    mediaOpts.credits          = true;
    mediaOpts.images           = true;
    mediaOpts.videos           = true;
    mediaOpts.language         = TmdbLanguage::es_MX;
    mediaOpts.fallbackLanguage = TmdbLanguage::en_US;

    TmdbMovieDetail movie;
    if (TmdbResult detailRes = client.GetMovieById(results.front().info.id, mediaOpts, movie); !detailRes)
    {
        std::cout << "Title: " << movie.alternative_name
                  << " (" << movie.name << ")\n"
                  << "Trailer: " << movie.trailer << "\n"
                  << "Overview: " << movie.overview << "\n";
    }
}
```

### 3. Download Images (To File or Memory)

```cpp
// Direct download to disk
TmdbResult fileRes = client.GetImageFromPathToFile(
    movie.poster_path,
    TmdbImgProfile::PosterW500(),
    "matrix_poster.jpg"
);

// Or download into a memory buffer with format detection
TmdbRawImage rawImg;
TmdbResult memRes = client.GetImageFromPath(
    movie.backdrop_path,
    TmdbImgProfile::BackDropW1280(),
    rawImg
);
if (!memRes)
{
    std::cout << "Downloaded " << rawImg.image.size() << " bytes.\n";
}
```

### 4. Find by External ID (IMDb, TVDB, Wikidata, etc.)

```cpp
TmdbFindResult found;
if (TmdbResult res = client.FindExternalId("tt0133093", TmdbSource::imdb_id, found, TmdbLanguage::en_US); !res)
{
    for (const auto& m : found.movies)
        std::cout << "Matched movie ID: " << m.info.id << " - " << m.info.name << "\n";
}
```

---

## Running Tests

* **Offline Unit Tests (`unittest`)**: Validates JSON deserialization, edge cases, retry jitter calculations, and utility mappings without network access.
  * **Linux/macOS/MSYS2**: Run `make check`.
  * **Visual Studio 2022**: Set `unittest` as Startup Project and run.
* **Live Integration Tests (`inttest`)**: Exercises real HTTPS calls against the TMDB API (requires a valid TMDB Bearer Token).
  * **Linux/macOS/MSYS2**: Run `make tests` and execute `./bin/inttest`.
  * **Visual Studio 2022**: Set `inttest` as Startup Project and run.

---

## License

This project is open-source and released for public use. See the [LICENSE](LICENSE) file for full details.
