[English](README.md) | [Español](README.es.md)

---

# AUTHOR

**Juan Carlos García Vázquez**

+ Date: January 15, 2026.
+ E-Mail: gavajc@gmail.com

# hutils

A collection of lightweight **header-only** utilities in modern C++ (compatible from **C++11 through C++23+**) designed for UTF-8 string manipulation, unified error/exception handling, and JSON processing.

Built with no unnecessary dependencies and without RTTI (`typeid`), making it ideal for both server/desktop applications and resource-constrained or embedded environments.

---

## 📁 Repository Structure

```text
hutils/
├── include/
│   ├── ansistrutils.hpp   # String manipulation, views, dates, URL encode/decode, and numeric conversions
│   ├── exerrdef.hpp       # Lightweight error codes (SEECode) and exceptions with context (CEEException)
│   └── jsonutils.hpp      # Parsing, validation, and serialization utilities built on Boost.JSON
├── tests/
│   ├── Makefile
│   ├── unittest_ansistrutils.cpp
│   ├── unittest_exerrdef.cpp
│   └── unittest_jsonutils.cpp
├── LICENSE
├── README.md
└── README.es.md
```

---

## 🧩 Included Modules

### 1. `ansistrutils.hpp` (`namespace StrUtils`)
Standalone library in pure standard C++ (no external dependencies; optionally compatible with `boost::string_view` by defining `__uboostview`):
* **`CStrView`:** Lightweight non-owning view interoperable across `const char*`, `std::string`, `std::string_view` (C++17+), and `boost::string_view`.
* **Case-insensitive comparators:** `SNoCaseCmpAsc` and `SNoCaseCmpDsc` with heterogeneous lookup (`is_transparent`) for `std::set` and `std::map`.
* **Text manipulation:** `StrToupper`, `StrTolower`, `StrTrim`, `EraseChars`, `ReplaceChar`, `StrReplaceString`, `FindSequence`, `CharRFind`, and `SplitPathNameExt`.
* **Tokenizers:** `StrTokeniza` (single- or multi-character delimiters, outputting to `std::vector` or `std::set`), `StrTokenizaKeys` (`key=value` pairs with optional URL decoding), and `StrTokenizaToNum`.
* **Safe numeric conversions:** `NumToStr` (no RTTI), `StrIsNum`, `TryStrToNum` (exception-free, supporting BIN, OCT, DEC, and HEX bases), and `StrToNum`.
* **URL encoding:** `PercentEncode` and `PercentDecode` compatible with various URI / AWS standards.
* **Dates and Timestamps:** `ValidateDateTime`, `StringDateToTimePoint`, `TimePointToUTCString`, `TimePointToLocalString`, `TimestampToUTCString`, `TimestampToLocalString`, and `GetCurrentTimeStamp`.

### 2. `exerrdef.hpp` (`namespace ExecErr`)
Hybrid system for projects combining exception-free code with exception-based code (compatible with C++11 and C++17+):
* **`SEECode`:** Lightweight structure featuring a boolean state (`explicit operator bool()`), numeric code, persistent category (`ErrorFamily`), message, and source context (`file`, `function`, `line`).
* **`CEEException`:** Exception derived from `std::exception` that encapsulates an `SEECode`.
* **Automatic context-capture macros:** `EXECERR_EECODE`, `EXECERR_THROW`, `EXECERR_THROW_CODE`, and `EXECERR_MOVE_CODE`.

### 3. `jsonutils.hpp` (`namespace JsonUtils`)
Practical wrapper over **Boost.JSON** (`>= 1.75`) integrated with `ExecErr::SEECode`:
* `ParseFromMemory`: Safe parsing from `std::string_view`, catching syntax and memory errors.
* `ParseFromFile`: Chunked reading (4 KB streaming) with optional support to ignore trailing extra data at the end of the file (`allowExtraData`).
* `ContainsValidJson`: Fast validation without building the DOM tree in memory.
* `GetValueAsString` and `PrettyPrint`: Direct node conversion and human-readable formatting with configurable indentation.

> **Note on Boost.JSON:** By default, `jsonutils.hpp` includes `<boost/json.hpp>` to link against the compiled library (`-lboost_json`). If you wish to use it in **header-only** mode within a single source file, define the `-DHUTILS_JSON_HEADER_ONLY` macro at compile time.

---

## 🛠️ Building and Running Tests

The `tests/` directory includes a cross-platform `Makefile` compatible with **Linux, macOS, MSYS2, MinGW, and Cygwin**:

```bash
cd tests

# Build and run all tests (if Boost is in system paths)
make

# Manually specifying the Boost headers path
make BOOST_INC=/path/to/boost_1_82_0

# View all available options (compiler, C++ standard, clean)
make help
```

---

## 📄 License

This project is distributed under the **MIT License**. See the [LICENSE](LICENSE) file for more details.
