[English](README.md) | [Español](README.es.md)

---

# AUTHOR

**Juan Carlos García Vázquez**

+   Date: January 15, 2026.
+ E-Mail: gavajc@gmail.com

# hutils

Colección de utilidades ligeras **header-only** en C++ moderno (compatible desde **C++11 hasta C++23+**) diseñadas para manipulación de cadenas UTF-8, manejo unificado de errores/excepciones y procesamiento de JSON.

Construida sin dependencias innecesarias ni uso de RTTI (`typeid`), ideal tanto para aplicaciones de servidor/escritorio como para entornos con recursos limitados o embebidos.

---

## 📁 Estructura del repositorio

```text
hutils/
├── include/
│   ├── ansistrutils.hpp   # Manipulación de cadenas, vistas, fechas, URL encode/decode y conversiones numéricas
│   ├── exerrdef.hpp       # Códigos de error ligeros (SEECode) y excepciones con contexto (CEEException)
│   └── jsonutils.hpp      # Utilidades de parseo, validación y serialización sobre Boost.JSON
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

## 🧩 Módulos incluidos

### 1. `ansistrutils.hpp` (`namespace StrUtils`)
Librería independiente en C++ estándar puro (sin dependencias externas, opcionalmente compatible con `boost::string_view` definiendo `__uboostview`):
* **`CStrView`:** Vista ligera no propietaria interoperable entre `const char*`, `std::string`, `std::string_view` (C++17+) y `boost::string_view`.
* **Comparadores sin distinción de mayúsculas:** `SNoCaseCmpAsc` y `SNoCaseCmpDsc` con búsqueda heterogénea (`is_transparent`) para `std::set` y `std::map`.
* **Manipulación de texto:** `StrToupper`, `StrTolower`, `StrTrim`, `EraseChars`, `ReplaceChar`, `StrReplaceString`, `FindSequence`, `CharRFind` y `SplitPathNameExt`.
* **Tokenizadores:** `StrTokeniza` (separadores de 1 o múltiples caracteres, salida a `std::vector` o `std::set`), `StrTokenizaKeys` (pares `clave=valor` con decodificación URL opcional) y `StrTokenizaToNum`.
* **Conversiones numéricas seguras:** `NumToStr` (sin RTTI), `StrIsNum`, `TryStrToNum` (sin excepciones, soportando bases BIN, OCT, DEC y HEX) y `StrToNum`.
* **Codificación URL:** `PercentEncode` y `PercentDecode` compatibles con distintos estándares URI / AWS.
* **Fechas y Timestamps:** `ValidateDateTime`, `StringDateToTimePoint`, `TimePointToUTCString`, `TimePointToLocalString`, `TimestampToUTCString`, `TimestampToLocalString` y `GetCurrentTimeStamp`.

### 2. `exerrdef.hpp` (`namespace ExecErr`)
Sistema híbrido para proyectos que combinan código sin excepciones con código basado en excepciones (compatible con C++11 y C++17+):
* **`SEECode`:** Estructura ligera con estado booleano (`explicit operator bool()`), código numérico, categoría persistente (`ErrorFamily`), mensaje y contexto de origen (`archivo`, `función`, `línea`).
* **`CEEException`:** Excepción derivada de `std::exception` que encapsula un `SEECode`.
* **Macros de captura automática de contexto:** `EXECERR_EECODE`, `EXECERR_THROW`, `EXECERR_THROW_CODE` y `EXECERR_MOVE_CODE`.

### 3. `jsonutils.hpp` (`namespace JsonUtils`)
Envoltorio práctico sobre **Boost.JSON** (`>= 1.75`) integrado con `ExecErr::SEECode`:
* `ParseFromMemory`: Parseo seguro desde `std::string_view` capturando errores de sintaxis y memoria.
* `ParseFromFile`: Lectura por bloques (*streaming* de 4 KB) con soporte opcional para ignorar datos extra al final del archivo (`allowExtraData`).
* `ContainsValidJson`: Validación rápida sin construir el árbol DOM en memoria.
* `GetValueAsString` y `PrettyPrint`: Conversión directa de nodos y formateo legible con indentación configurable.

> **Nota sobre Boost.JSON:** Por defecto `jsonutils.hpp` incluye `<boost/json.hpp>` para enlazarse contra la librería compilada (`-lboost_json`). Si deseas usarlo en modo **header-only** en un único archivo fuente, define la macro `-DHUTILS_JSON_HEADER_ONLY` al compilar.

---

## 🛠️ Compilación y ejecución de pruebas

El directorio `tests/` incluye un `Makefile` multiplataforma compatible con **Linux, macOS, MSYS2, MinGW y Cygwin**:

```bash
cd tests

# Compilar y ejecutar todas las pruebas (si Boost está en las rutas del sistema)
make

# Especificando la ruta de headers de Boost manualmente
make BOOST_INC=/ruta/a/boost_1_82_0

# Ver todas las opciones disponibles (compilador, estándar C++, limpieza)
make help
```

---

## 📄 Licencia

Este proyecto se distribuye bajo la **Licencia MIT**. Consulta el archivo [LICENSE](LICENSE) para más detalles.
