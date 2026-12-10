[English](README.md) | [Español](README.es.md)

---

# AUTOR

**Juan Carlos García Vázquez**

+ Fecha: 07 de diciembre de 2026.
+ Correo electrónico: gavajc@gmail.com

# HttpClient

Un cliente HTTP/HTTPS pequeño y bloqueante para C++17 construido sobre [Boost.Beast](https://boost.org).

Ofrece una API síncrona sencilla (`Connect`, `Write`, `Read`, `Close`) con tiempos de espera (*timeouts*) reales, verificación adecuada de certificados TLS y una regla clara sobre qué hacer cuando falla una conexión. Las peticiones y respuestas utilizan los tipos estándar de Beast, por lo que no hay nada nuevo que aprender para manejarlas.

---

## 📁 Estructura del proyecto

```text
httpclient/
├── include/
│   ├── httpclient.h   # Archivo de cabecera de httpclient con las declaraciones públicas
├── src/
│   └── httpclient.cpp # Archivo fuente con toda la implementación de la capa de transporte http(s)
├── test/
│   └── testclient.cpp # Código fuente para las pruebas offline y online
├── Makefile
├── LICENSE
├── README.md
└── README.es.md
```

---

## Características

- **API bloqueante con tiempos de espera reales.** La conexión, escritura, lectura y el cierre TLS tienen cada uno su propio límite. Internamente utiliza las operaciones asíncronas de Asio con un `io_context` privado, pero nada de eso es visible para el usuario.
- **HTTP y HTTPS** a través de la misma clase (`ProtocolType::http` / `ProtocolType::https`).
- **Verificación de certificados que comprueba el host.** El certificado debe ser de confianza *y* coincidir con el nombre de host (o la dirección IP) al que te conectaste. Se envía SNI para nombres DNS.
- **Almacén de confianza del sistema** en Linux (rutas predeterminadas de OpenSSL) y Windows (OpenSSL 3.2 o superior), además de `SetCaFile` para autoridades certificadoras (CA) privadas o corporativas. El soporte para macOS es experimental (ver más abajo).
- **Streaming en ambas direcciones.** Lee respuestas grandes con `buffer_body` y sube datos mediante codificación de transferencia fragmentada (*chunked*) sin necesidad de tener todo el cuerpo en memoria.
- **Códigos de error o excepciones.** Cada operación cuenta con una versión que recibe `error_code` y, a menos que se defina `BOOST_NO_EXCEPTIONS`, una versión que lanza excepciones.
- **Cabecera ligera.** Los tipos de Beast están declarados por adelantado (*forward declared*), por lo que `httpclient.h` no arrastra las cabeceras de Beast en cada archivo que lo incluya. La implementación está oculta detrás de un patrón *pimpl*.
- **Solo movible (*move-only*)**, una conexión por instancia.

## Requisitos

| Componente | Versión |
|------------|---------|
| Estándar C++ | C++17 |
| Boost | 1.82 o superior (uso *header-only*; probado con 1.82 y 1.92) |
| OpenSSL | 3.x o 4.x |

Plataformas probadas hasta ahora: Windows 10 con Visual Studio 2022 y con MSYS2 UCRT64 (GCC). Linux y macOS se describen en la sección [Estado](#estado).

## Compilación

La librería consta de dos archivos: `httpclient.h` y `httpclient.cpp`. Añádelos a tu proyecto y enlaza contra OpenSSL.

Se incluye un `Makefile` para GCC/Clang con los siguientes objetivos (*targets*):

```bash
make            # Compila la librería estática (libhttpclient.a), el binario de pruebas y ejecuta las pruebas offline y online (por defecto)
make static     # Compila únicamente la librería estática
make compile    # Compila la librería estática y el binario de pruebas sin ejecutarlas
make tests      # Ejecuta las pruebas offline y online (utiliza un servidor local para las pruebas offline)
make help       # Muestra las opciones de make

make clean
```

Variables que puedes sobreescribir: `CXX`, `BOOST_INC`, `OPENSSL_INC`, `OPENSSL_LIB`.

Notas sobre compiladores:

- **MSVC:** compila `httpclient.cpp` con `/bigobj` (Beast y Asio generan archivos objeto muy grandes).
- **MinGW:** añade `-Wa,-mbig-obj` y define `_WIN32_WINNT=0x0A00`. Enlaza con `-lws2_32 -lmswsock -lcrypt32`. Utiliza una cadena de herramientas mingw-w64 real (`g++ -dumpmachine` debe imprimir algo como `x86_64-w64-mingw32`), no el compilador de MSYS/Cygwin.
- **Linux:** enlaza con `-pthread`.
- **macOS:** enlaza con `-framework Security -framework CoreFoundation`.
- **Ejecución en Windows fuera de la terminal MSYS2:** el ejecutable necesita sus DLLs junto a él (`ldd tu_programa.exe` muestra cuáles son), o bien enlázalo de forma estática.

## Uso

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

Si prefieres usar excepciones, llama a las versiones sin el parámetro `error_code`; estas lanzan `boost::system::system_error`.

### Tiempos de espera (Timeouts)

```cpp
Timeouts timeouts;
timeouts.connect  = std::chrono::seconds(5);    // Conexión TCP + handshake TLS, en total
timeouts.read     = std::chrono::seconds(20);   // Inactividad máxima durante la lectura
timeouts.write    = std::chrono::seconds(20);
timeouts.shutdown = std::chrono::milliseconds(500);
client.SetTimeouts(timeouts);
```

Un valor de cero significa "sin límite". La lectura utiliza un tiempo de espera por *inactividad*: se renueva cada vez que llegan datos, por lo que una descarga grande que sigue avanzando no se interrumpe.

### Lectura de una respuesta grande

Con `buffer_body`, `Read` devuelve `http::error::need_buffer` cuando tu búfer está lleno. Esto no es un error y la conexión permanece abierta: consume los datos, apunta el búfer nuevamente hacia espacio libre y vuelve a llamar a `Read` hasta que `parser.is_done()` sea verdadero.

```cpp
http::response_parser<http::buffer_body> parser;
char chunk[8192];

while (!parser.is_done())
{
    parser.get().body().data = chunk;
    parser.get().body().size = sizeof(chunk);

    client.Read(parser, ec);
    if (ec && ec != http::error::need_buffer) break;    // un error real

    std::size_t received = sizeof(chunk) - parser.get().body().size;
    // ... usar chunk[0 .. received)
}
```

### Subida en streaming (chunked)

```cpp
http::request<http::buffer_body> request{http::verb::post, "/upload", 11};
request.set(http::field::host, "example.com");
request.set(http::field::transfer_encoding, "chunked");
request.body().data = nullptr;
request.body().more = true;

StreamingRequest serializer(request);        // http::request_serializer<http::buffer_body>
client.WriteHeader(serializer, ec);

// por cada fragmento de datos que tengas:
request.body().data = piece;
request.body().size = piece_size;
request.body().more = true;
client.Write(serializer, ec);                // need_buffer significa "fragmento enviado, dame el siguiente"

// para finalizar:
request.body().data = nullptr;
request.body().more = false;
client.Write(serializer, ec);                // repetir en bucle mientras (!serializer.is_done())
```

El código `need_buffer` devuelto por `Write(StreamingRequest&)` tampoco es un fallo. Cualquier otro error cierra la conexión y la subida debe reiniciarse con una nueva petición y un nuevo serializador.

## Manejo de conexiones y errores

Estas son las reglas que sigue el cliente y en las que puedes confiar:

- **Cualquier error en `Connect`, `Write` o `Read` deja el objeto limpio:** la conexión se cierra e `IsConnected()` devuelve `false`. La única excepción es `need_buffer`, que no es un error.
- **`IsConnected() == true` no garantiza que el servidor siga ahí.** TCP no puede saberlo sin enviar algo. Solo significa que no se ha detectado ningún fallo hasta el momento. Un servidor que cerró una conexión *keep-alive* inactiva se descubrirá en el siguiente `Write` o `Read`.
- **Para reintentar, vuelve a conectar y empieza de nuevo** con un nuevo parser y una petición reconstruida. El cliente no reintenta por sí mismo, ya que solo tu código sabe si es seguro repetir la petición.
- **Los códigos de estado HTTP no son errores del cliente.** Un `500` o un `429` es un intercambio exitoso; queda en tus manos qué hacer con ellos.
- Llamar a `Connect` hacia el mismo host al que ya estás conectado no hace nada. Llamar a `Connect` hacia un host diferente falla con `already_connected`: llama primero a `Close`.
- La respuesta cierra la conexión cuando el servidor lo indica (`Connection: close`) o cuando el protocolo lo requiere.

## TLS

- Se verifica la cadena de certificados y el certificado debe coincidir con el host. Para nombres DNS, no se aceptan comodines parciales (*partial wildcards*). Para direcciones IP, el certificado debe tener una entrada IP en sus nombres alternativos del sujeto (*Subject Alternative Names*).
- **Linux:** se utilizan las rutas predeterminadas de OpenSSL.
- **Windows:** se utiliza el almacén `ROOT` del sistema. Esto requiere OpenSSL 3.2 o superior; con una versión anterior de OpenSSL solo están disponibles las rutas predeterminadas y `SetCaFile`.
- **macOS (experimental, sin probar):** los certificados raíz del sistema se cargan en OpenSSL. Los ajustes de confianza de Acceso a Llaveros (*Keychain Access*, como "No confiar nunca") **no** se aplican. Tu programa debe enlazar contra los frameworks `Security` y `CoreFoundation`. Usa `SetCaFile` si necesitas algo más preciso.
- **Autoridades certificadoras (CA) privadas o corporativas:** `client.SetCaFile("/ruta/a/ca.pem")`.

### Tiempos de espera en el handshake con OpenSSL 3.5 o superior

OpenSSL 3.5 y versiones posteriores ofrecen por defecto un grupo de intercambio de claves híbrido poscuántico, lo que hace que el primer mensaje del *handshake* sea más grande. Algunos servidores y dispositivos de red no lo manejan bien y la conexión termina en *timeout*. Si esto ocurre, ofrece únicamente grupos clásicos:

```cpp
client.SetTlsGroups("X25519:P-256");
```

Esto cambia únicamente el intercambio de claves; la verificación de certificados y el cifrado de datos no se ven afectados.

## Limitaciones

- **Seguridad en hilos (*Thread-safety*).** Debes usar cada instancia desde un solo hilo a la vez. Utiliza una instancia por hilo o por conexión.
- **La resolución DNS no está cubierta por los tiempos de espera.** `Connect(host, port)` resuelve el nombre mediante una llamada síncrona cuya duración depende del sistema operativo. Si necesitas controlarlo, resuelve el nombre por tu cuenta y usa `Connect(endpoints, ec)`.
- **Una petición a la vez** por conexión (sin *pipelining*, sin HTTP/2).
- **Excepciones deshabilitadas:** con `BOOST_NO_EXCEPTIONS`, la API de códigos de error funciona, pero tu programa debe proveer `boost::throw_exception` tal como lo requiere Boost. Este modo no está garantizado para la primera versión.
- Sin cookies, redirecciones, proxies ni descompresión automática. Es una capa de transporte, no un cliente completo con todas las funciones.

## Estado

| Plataforma | Estado |
|------------|--------|
| Windows 10, Visual Studio 2022 (Boost 1.82, OpenSSL 3.6.3) | Compila, todas las pruebas pasan |
| Windows 10, MSYS2 UCRT64 (GCC, Boost 1.92, OpenSSL 4.1) | Compila, todas las pruebas pasan |
| Linux (GCC, Boost 1.83, OpenSSL 3.0.13) | Compila, todas las pruebas pasan |
| macOS | Sin probar; la carga de certificados raíz es experimental |

Se agradecen reportes desde otras plataformas.

## Pruebas

`make tests` ejecuta primero las pruebas locales, iniciando un servidor local dentro del programa de pruebas para verificar, entre otras cosas: tiempos de espera de lectura, reconexión tras un fallo, las reglas de conexión, streaming con `buffer_body`, subida fragmentada (*chunked*) y TLS con certificados generados (válido para dirección IP, válido para nombre DNS, y rechazo ante host incorrecto o certificado no confiable). Una vez finalizadas las pruebas locales, añade comprobaciones contra servidores reales en internet, por lo que requiere acceso a la red.

## Licencia

Este proyecto se distribuye bajo la **Licencia MIT**. Consulta el archivo [LICENSE](LICENSE) para más detalles.
