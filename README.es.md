[English](README.md) | [Español](README.es.md)

---

# AUTHOR

**Juan Carlos García Vázquez**

+ Date: 2026-12-09
+ Correo electrónico: gavajc@gmail.com

---

# tmdbclient

Librería cliente moderna y de alto rendimiento en **C++17** para la [API v3 de The Movie Database (TMDB)](https://themoviedb.org), construida sobre **Boost** (`Beast`, `Asio`, `JSON`, `URL`) y **OpenSSL**.

Diseñada para aplicaciones multihilo, `tmdbclient` ofrece un pool de conexiones HTTPS persistentes, resolución DNS asíncrona con caché por TTL, reintentos automáticos con *Exponential Backoff* y *Full Jitter* ante límites de tasa (*rate limits*), mapeo JSON fuertemente tipado y descarga binaria directa de imágenes a memoria o disco.

---

## Características

* **Pool de Conexiones HTTPS Persistentes (`TmdbPoolExecutor`)**: Mantiene pools de conexiones separados y configurables para el endpoint de la API (`api.themoviedb.org`) y el CDN de imágenes (`image.tmdb.org`), recargando automáticamente el pool de imágenes si la configuración de TMDB cambia.
* **Caché DNS Segura en Hilos con Timeout (`TmdbDNSResolver`)**: Resuelve nombres de dominio de forma asíncrona con un TTL configurable (por defecto: 300 s) y evita consultas duplicadas (*thundering-herd*) cuando múltiples hilos solicitan el mismo host simultáneamente.
* **Política Inteligente de Reintentos (`TmdbRetryPolicy`)**: Gestiona errores transitorios de red, errores de servidor `5xx` y respuestas `429 Too Many Requests` / `503 Service Unavailable` mediante **Exponential Backoff + Full Jitter**, respetando la cabecera HTTP `Retry-After` de TMDB (tanto en segundos enteros como en formato de fecha HTTP).
* **Mapeo JSON Sin Código Repetitivo**: Utiliza `Boost.JSON` (`tag_invoke`) para deserializar las respuestas de TMDB directamente en estructuras C++17 limpias (`TmdbMovieDetail`, `TmdbTvShowDetail`, `TmdbPersonDetail`, `TmdbSeasonDetail`, `TmdbEpisodeDetail`, `TmdbAggregateCredits`, etc.).
* **Descarga Flexible de Imágenes**: Descarga fondos (*backdrops*), logotipos, pósteres, perfiles y fotogramas (*stills*) ya sea en un búfer de memoria (`std::vector<std::byte>`) con detección de formato (`JPEG`, `PNG`, `SVG`) o directamente a disco mediante `boost::beast::http::file_body`. Selecciona automáticamente el tamaño disponible más cercano si el perfil solicitado no existe.
* **Soporte Multi-idioma con *Fallback***: Etiquetas de idioma IETF integradas (`en-US`, `es-MX`, `es-ES`, `pt-BR`, `fr-FR`, `ja-JP`, etc.) con resolución automática de idioma de respaldo para metadatos localizados, galerías de imágenes y tráileres oficiales.
* **Reporte de Errores Sin Excepciones**: Las operaciones devuelven `TmdbResult` encapsulando `ExecErr::SEECode`, proporcionando códigos de error estructurados, familias de error (`http.error.code`, `http.response.error`, `logic.error`, `stdlib.error`) y mensajes detallados.

---

## Estructura del Proyecto

```text
tmdbclient/
├── .gitignore
├── LICENSE
├── Makefile                  # Script de compilación multiplataforma (Linux / macOS / MSYS2-UCRT64)
├── README.md                 # Documentación en inglés
├── README.es.md              # Documentación en español
├── deps/                     # Dependencias externas gestionadas mediante git subtree
│   ├── httpclient/           # Cliente HTTP/HTTPS bloqueante sobre Boost.Beast y OpenSSL
│   └── hutils/               # Utilidades de cadenas, códigos de error y Boost.JSON
├── include/                  # Cabeceras públicas de la librería
│   ├── tmdbclient.hpp        # Fachada principal del cliente plantilla (TmdbClient<TExecutor>)
│   ├── tmdbdefs.hpp          # Enumeraciones, opciones, perfiles de imagen y tipos de resultado
│   ├── tmdbexport.h          # Macros de visibilidad de símbolos compartidos/estáticos (TMDB_API)
│   ├── tmdbmap.h             # Estructuras de datos mapeadas desde las respuestas JSON de TMDB
│   ├── tmdbpoolexecutor.h    # Ejecutor HTTPS con pool de conexiones (PIMPL)
│   └── tmdbutils.hpp         # Utilidades de idiomas, perfiles y cálculo de reintentos/jitter
├── msvc/                     # Solución y archivos de proyecto de Visual Studio 2022
│   ├── Directory.Build.props # Rutas centralizadas de Boost y OpenSSL y opciones del compilador
│   ├── tmdbclient.sln
│   ├── tmdbclient/           # Proyecto de la librería (DLL / Librería Estática)
│   ├── unittest/             # Proyecto de pruebas unitarias offline
│   └── inttest/              # Proyecto de pruebas de integración en vivo
├── src/                      # Archivos de implementación interna
│   ├── tmdbdnsresolver.hpp   # Resolvedor DNS con caché TTL seguro en hilos
│   ├── tmdbmapinvoke.cpp     # Implementaciones tag_invoke de Boost.JSON
│   ├── tmdbmapinvoke.h       # Declaraciones tag_invoke de Boost.JSON
│   ├── tmdbpoolexecutor.cpp  # Implementación del pool de conexiones y ejecución de peticiones
│   ├── tmdbrequest.hpp       # Constructores de peticiones HTTP
│   └── tmdbresponse.hpp      # Analizadores de respuestas HTTP y extractores de errores
└── tests/
    ├── integration/
    │   └── inttest.cpp       # Pruebas de integración contra la API real de TMDB
    └── unit/
        ├── unittest.cpp      # Pruebas unitarias offline
        └── unittestdata.hpp  # Datos JSON simulados (fixtures)
```

---

## Requisitos y Dependencias

* **Compilador**: Compilador compatible con C++17 (`GCC >= 9`, `Clang >= 10` o `MSVC v143` / Visual Studio 2022).
* **Boost (`>= 1.80`)**:
  * *Header-only*: `Boost.Beast`, `Boost.Asio`
  * Librerías compiladas: `Boost.JSON` (`boost_json`), `Boost.URL` (`boost_url`)
* **OpenSSL (`>= 1.1.1`, se recomienda `3.2+` en Windows)**: `libssl` y `libcrypto`.
  * *Nota sobre Windows*: Compilar con OpenSSL 3.2 o superior habilita la carga automática del almacén de certificados ROOT del sistema de Windows (`org.openssl.winstore:`).
  * *Nota sobre macOS*: Enlazar contra `-framework Security -framework CoreFoundation` (gestionado automáticamente por el `Makefile`).
* **Dependencias Incluidas (`deps/`)**:
  * [`hutils`](https://github.com): Utilidades *header-only* para manejo de cadenas, JSON y errores.
  * [`httpclient`](https://github.com): Cliente ligero HTTP/HTTPS sobre Boost.Beast y OpenSSL.

---

## Compilación e Instalación

### Linux / macOS / MSYS2 (MinGW UCRT64) mediante `Makefile`

El `Makefile` raíz detecta automáticamente tu plataforma (`linux`, `macos` o `windows` bajo MSYS2/MinGW) y compila tanto la librería estática (`libtmdbclient.a`) como la compartida (`libtmdbclient.so` / `.dylib` / `.dll`).

```bash
# Compilar librería estática y compartida (por defecto)
make

# Compilar únicamente la librería estática o la compartida
make static
make shared

# Compilar librerías junto con las pruebas unitarias y de integración
make all

# Compilar y ejecutar las pruebas unitarias offline
make check

# Instalar cabeceras y librerías (PREFIX=/usr/local por defecto)
sudo make install

# Limpiar archivos generados (build/, lib/, bin/)
make clean
```

#### Variables Personalizables del `Makefile`

Puedes sobrescribir cualquiera de estas variables desde la línea de comandos (por ejemplo, `make DEBUG=1 BOOST_DIR=/opt/boost/include`):

| Variable | Descripción | Valor por defecto |
| :--- | :--- | :--- |
| `DEBUG` | Establecer en `1` para compilación de depuración (`-O0 -g` y sufijos `-d` de Boost) | `0` |
| `CXX` | Ejecutable del compilador C++ | `g++` |
| `BOOST_DIR` | Ruta a las cabeceras de Boost | *(por defecto del sistema)* |
| `BOOST_LIB_DIR` | Ruta a las librerías compiladas de Boost | *(por defecto del sistema)* |
| `BOOST_VERSION` | Sufijo de versión de Boost (ej. `1_82`) | *(vacío)* |
| `GCC_VERSION` | Etiqueta de versión de GCC para librerías versionadas de Boost (ej. `13`) | *(vacío)* |
| `OPENSSL_DIR` | Ruta a las cabeceras de OpenSSL | *(por defecto del sistema)* |
| `OPENSSL_LIB_DIR` | Ruta a las librerías de OpenSSL | *(por defecto del sistema)* |
| `PREFIX` | Directorio de instalación para `make install` / `make uninstall` | `/usr/local` |

---

### Windows mediante Visual Studio 2022 (`msvc/tmdbclient.sln`)

1. **Configurar Rutas de Dependencias**: Abre `msvc/Directory.Build.props` (o define las variables de entorno correspondientes) y verifica las rutas hacia tus instalaciones de Boost y OpenSSL:
   ```xml
   <BOOST_DIR Condition="'\$(BOOST_DIR)' == ''">C:\Develop\boost_1_82_0</BOOST_DIR>
   <BOOST_LIB_DIR Condition="'\((BOOST_LIB_DIR)' == ''">\)(BOOST_DIR)\lib64-msvc-14.3</BOOST_LIB_DIR>
   <OPENSSL_DIR Condition="'\$(OPENSSL_DIR)' == ''">C:\Develop\vcpkg\installed\x64-windows</OPENSSL_DIR>
   ```
2. **Seleccionar Configuración de Compilación**: Abre `msvc/tmdbclient.sln` en Visual Studio 2022.
   > **Nota:** Visual Studio selecciona **`Debug | x64`** por defecto al abrir la solución. Si deseas compilar en modo **Release** o como **Librería Estática**, debes cambiar manualmente la configuración activa en la barra de herramientas antes de compilar:
   * `Debug | x64` — Librería compartida (`tmdbclient.dll`) con símbolos de depuración.
   * `Release | x64` — Librería compartida optimizada (`tmdbclient.dll`).
   * `DebugStatic | x64` — Librería estática (`tmdbclient.lib`) con símbolos de depuración.
   * `ReleaseStatic | x64` — Librería estática optimizada (`tmdbclient.lib`).
3. **Consumir la Librería**:
   * Al enlazar contra la librería **compartida** (`tmdbclient.dll`), no se requiere ninguna macro adicional del preprocesador (`TMDB_API` se resuelve como `__declspec(dllimport)`).
   * Al enlazar contra la librería **estática** (`tmdbclient.lib` / `libtmdbclient.a`), define `TMDB_STATIC_DEFINE` en tu proyecto consumidor.

---

## Guía Rápida y Ejemplos de Uso

### 1. Inicializar el Cliente

Instancia `TmdbClient<TmdbPoolExecutor>` utilizando tu **Token de Acceso de Lectura de la API de TMDB (Bearer Token)**. Al construirse, el cliente consulta automáticamente el endpoint `/3/configuration` de TMDB para configurar las URLs base y los tamaños disponibles de imágenes.

```cpp
#include <iostream>
#include "tmdbclient.hpp"
#include "tmdbpoolexecutor.h"

using namespace Tmdb::Api;

int main()
{
    const std::string bearerToken = "TU_TOKEN_BEARER_DE_TMDB";

    // Configurar tamaños de los pools de conexiones (API y CDN de imágenes)
    TmdbPoolOptions poolOpts;
    poolOpts.apiPoolSize = 4;
    poolOpts.imgPoolSize = 2;

    // Configurar timeouts y política de reintentos (opcional)
    TmdbOptions opts;
    opts.timeouts.connectTimeout = std::chrono::milliseconds(10000);
    opts.timeouts.ioTimeout      = std::chrono::milliseconds(30000);
    opts.retries.maxRetries      = 3;

    try
    {
        TmdbClient<TmdbPoolExecutor> client(bearerToken, poolOpts, opts);
        std::cout << "¡Conectado! Endpoint de imágenes: "
                  << client.GetTmdbConfig().images.baseEndpoint << "\n";
    }
    catch (const ExecErr::CEEException& ex)
    {
        std::cerr << "Error al inicializar: " << ex.error() << "\n";
        return 1;
    }

    return 0;
}
```

### 2. Buscar Películas y Obtener Detalles Completos

```cpp
// Buscar una película por título y año
TmdbSearchOptions searchOpts;
searchOpts.year         = 1999;
searchOpts.language     = TmdbLanguage::es_MX;
searchOpts.maxPages     = 1;
searchOpts.adultContent = false;

std::vector<TmdbMovieResult> results;
if (TmdbResult res = client.SearchMovie("The Matrix", searchOpts, results); res)
{
    std::cerr << "Error en búsqueda [" << res.error.name << ":" << res.error.code << "]: "
              << res.error.message << "\n";
}
else if (!results.empty())
{
    // Obtener detalles completos con créditos, imágenes y videos
    TmdbMediaOptions mediaOpts;
    mediaOpts.credits          = true;
    mediaOpts.images           = true;
    mediaOpts.videos           = true;
    mediaOpts.language         = TmdbLanguage::es_MX;
    mediaOpts.fallbackLanguage = TmdbLanguage::en_US;

    TmdbMovieDetail movie;
    if (TmdbResult detailRes = client.GetMovieById(results.front().info.id, mediaOpts, movie); !detailRes)
    {
        std::cout << "Título: " << movie.alternative_name
                  << " (" << movie.name << ")\n"
                  << "Tráiler: " << movie.trailer << "\n"
                  << "Sinopsis: " << movie.overview << "\n";
    }
}
```

### 3. Descargar Imágenes (A Archivo o a Memoria)

```cpp
// Descarga directa a disco
TmdbResult fileRes = client.GetImageFromPathToFile(
    movie.poster_path,
    TmdbImgProfile::PosterW500(),
    "matrix_poster.jpg"
);

// O descarga en un búfer de memoria con detección de formato
TmdbRawImage rawImg;
TmdbResult memRes = client.GetImageFromPath(
    movie.backdrop_path,
    TmdbImgProfile::BackDropW1280(),
    rawImg
);
if (!memRes)
{
    std::cout << "Descargados " << rawImg.image.size() << " bytes.\n";
}
```

### 4. Buscar por ID Externo (IMDb, TVDB, Wikidata, etc.)

```cpp
TmdbFindResult found;
if (TmdbResult res = client.FindExternalId("tt0133093", TmdbSource::imdb_id, found, TmdbLanguage::en_US); !res)
{
    for (const auto& m : found.movies)
        std::cout << "Película encontrada ID: " << m.info.id << " - " << m.info.name << "\n";
}
```

---

## Ejecución de Pruebas

* **Pruebas Unitarias Offline (`unittest`)**: Validan la deserialización JSON, casos límite, cálculos de *jitter* para reintentos y mapeos de utilidades sin conexión a red.
  * **Linux/macOS/MSYS2**: Ejecuta `make check`.
  * **Visual Studio 2022**: Establece `unittest` como proyecto de inicio y ejecútalo.
* **Pruebas de Integración en Vivo (`inttest`)**: Realizan llamadas HTTPS reales contra la API de TMDB (requiere un Token Bearer válido de TMDB).
  * **Linux/macOS/MSYS2**: Ejecuta `make tests` y luego `./bin/inttest`.
  * **Visual Studio 2022**: Establece `inttest` como proyecto de inicio y ejecútalo.

---

## Licencia

Este proyecto es de código abierto y se distribuye para uso público. Consulta el archivo [LICENSE](LICENSE) para más detalles.
