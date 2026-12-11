# `mininet_b` — Librería de red y descargas para Cbita

`mininet_b` es la librería ligera de comunicaciones en red de **Cbita**, escrita en **C++17** sobre sockets POSIX y OpenSSL. Está diseñada para consultar servicios HTTP/HTTPS, inspeccionar el estado de la red y gestionar descargas (en disco, en memoria o en streaming), con soporte para descarga paralela por trozos y seguimiento de progreso.

---

## Índice

1. [Arquitectura e integración](#1-arquitectura-e-integración)
2. [Módulo `core` (URLs y cabeceras)](#2-módulo-core-urls-y-cabeceras)
3. [Módulo `http` (Cliente HTTP/HTTPS y funciones rápidas)](#3-módulo-http-cliente-httphttps-y-funciones-rápidas)
4. [Módulo `download` (Descargas, trozos paralelos y gestor de cola)](#4-módulo-download-descargas-trozos-paralelos-y-gestor-de-cola)
5. [Módulo `info` (Diagnóstico e información de red)](#5-módulo-info-diagnóstico-e-información-de-red)
6. [Ejemplos prácticos](#6-ejemplos-prácticos)
7. [Consideraciones técnicas](#7-consideraciones-técnicas)

---

## 1. Arquitectura e integración

### Estructura de archivos

La librería separa las cabeceras públicas (`include/net/`) de la implementación modular (`src/utils/net/`):

```text
include/net/                          src/utils/net/
├── mininet_b.hpp                     ├── README.md
├── core/                             ├── core/
│   ├── headers.hpp                   │   ├── headers.cpp
│   └── url.hpp                       │   └── url.cpp
├── http/                             ├── http/
│   ├── client.hpp                    │   ├── client.cpp
│   └── types.hpp                     │   ├── transport.hpp (interno)
├── download/                         │   └── transport.cpp
│   ├── manager.hpp                   ├── download/
│   ├── strategies.hpp                │   ├── task_state.hpp (interno)
│   ├── task.hpp                      │   ├── task.cpp
│   └── types.hpp                     │   ├── stream_downloader.cpp
└── info/                             │   ├── chunked_downloader.cpp
    └── net_info.hpp                  │   ├── engine.cpp
                                      │   └── manager.cpp
                                      └── info/
                                          └── net_info.cpp
```

### Inclusión y compilación

Todas las utilidades de `src/utils/net/` se compilan automáticamente dentro de `build/libcbita_utils.a` mediante el `Makefile` del proyecto. El sistema de compilación añade `-pthread` y, si OpenSSL está disponible (`pkg-config --exists openssl`), habilita el soporte HTTPS definiendo `MININET_B_HAS_OPENSSL` y enlazando `-lssl -lcrypto`.

Se puede incluir la librería completa mediante la cabecera maestra:

```cpp
#include <net/mininet_b.hpp>
```

O incluir únicamente el submódulo necesario:

```cpp
#include <net/core/url.hpp>
#include <net/http/client.hpp>
#include <net/download/manager.hpp>
#include <net/info/net_info.hpp>
```

Todos los símbolos residen en el espacio de nombres `mininet_b`.

---

## 2. Módulo `core` (URLs y cabeceras)

### `Url` y utilidades de codificación (`net/core/url.hpp`)

Representa y valida direcciones `http://` y `https://`, incluyendo direcciones IPv6 entre corchetes, puertos explícitos, `userInfo`, rutas, parámetros de consulta y fragmentos.

| Símbolo | Descripción |
| --- | --- |
| `enum class Scheme { HTTP, HTTPS }` | Esquema de transporte soportado. |
| `schemeToString(Scheme)` | Devuelve `"http"` o `"https"`. |
| `Url::parse(std::string_view)` | Parsea una URL y devuelve `std::optional<Url>`. |
| `Url::resolve(std::string_view)` | Resuelve una ruta relativa, relativa al esquema (`//host/...`) o absoluta usando la URL actual como base. |
| `Url::toString()` | Reconstruye la URL completa en texto. |
| `Url::hostHeader()` | Genera el valor para la cabecera `Host` (añadiendo `:puerto` si no es el puerto por defecto). |
| `Url::requestTarget()` | Devuelve `path` y `?query` listos para la línea de petición HTTP. |
| `Url::defaultPort()` / `hasExplicitPort()` | Puerto estándar del esquema (`80` o `443`) y comprobación de puerto personalizado. |
| `urlEncode(std::string_view)` | Codifica texto en formato percent-encoding (RFC 3986). |
| `urlDecode(std::string_view)` | Decodifica secuencias `%XX` y `+`. |
| `buildQuery(params)` | Construye una cadena `clave=valor&...` codificando automáticamente nombres y valores. |

```cpp
auto base = mininet_b::Url::parse("https://repo.ejemplo.org/pkgs/index.json");
if (base) {
    auto destino = base->resolve("../archivos/app.tar.gz");
    std::string qs = mininet_b::buildQuery({{"pkg", "cbita"}, {"ver", "1.2"}});
}
```

### `Headers` (`net/core/headers.hpp`)

Contenedor de cabeceras HTTP con búsqueda insensible a mayúsculas y minúsculas, manteniendo el orden de inserción y permitiendo múltiples valores por clave.

| Método | Descripción |
| --- | --- |
| `set(key, value)` | Reemplaza cualquier valor previo de `key` y establece el nuevo. |
| `add(key, value)` | Añade una entrada adicional sin eliminar las existentes. |
| `remove(key)` / `clear()` | Elimina las entradas de `key` o vacía todas las cabeceras. |
| `has(key)` | Indica si existe al menos una cabecera con ese nombre. |
| `get(key)` | Devuelve `std::optional<std::string>` con el primer valor asociado. |
| `getAll(key)` | Devuelve `std::vector<std::string>` con todos los valores asociados. |
| `empty()` / `size()` / `entries()` | Consulta de tamaño y acceso a la lista completa de pares `(clave, valor)`. |

---

## 3. Módulo `http` (Cliente HTTP/HTTPS y funciones rápidas)

### Tipos principales (`net/http/types.hpp`)

- **`Method`**: `GET`, `POST`, `HEAD`, `PUT`, `DELETE`, `PATCH`, `OPTIONS` (convertible a texto con `methodToString`).
- **`RequestOptions`**: configuración por petición o por cliente:
  - `headers`: cabeceras personalizadas.
  - `connectTimeoutMs` (`10000`) y `readTimeoutMs` (`30000`).
  - `followRedirects` (`true`) y `maxRedirects` (`10`).
  - `verifyTls` (`true`): valida certificado y nombre de host en conexiones HTTPS.
  - `userAgent` (`"mininet_b/1.0 (Cbita)"`).
  - `readBufferSize` (`65536` bytes).
  - `cancelToken`: puntero opcional a `std::atomic<bool>` para interrumpir la operación.
- **`Response`**:
  - `statusCode`, `statusText`, `headers`, `body` (`std::string`), `finalUrl`, `error`.
  - `ok()`: `true` si no hubo error de transporte y `200 <= statusCode < 300`.
  - `isRedirect()`: `true` en códigos `301, 302, 303, 307, 308`.
  - `contentLength()`: devuelve `std::optional<uint64_t>` si el servidor informó `Content-Length`.
  - `acceptsRanges()`: `true` si `Accept-Ranges` incluye `bytes`.
  - `bodyBytes()`: devuelve una copia de `body` como `std::vector<uint8_t>`.
- **Callbacks**:
  - `DataCallback`: `bool(const char* data, size_t size)`. Devolver `false` cancela la recepción.
  - `ProgressCallback`: `void(const TransferProgress&)`.

### `HttpClient` y funciones rápidas (`net/http/client.hpp`)

`HttpClient` gestiona conexiones TCP/TLS, redirecciones, decodificación `Transfer-Encoding: chunked` y recepción en memoria o en streaming.

| Método / Función | Descripción |
| --- | --- |
| `HttpClient::request(method, url, body, opts, onChunk, onProgress)` | Ejecuta una petición completa; si `onChunk` es válido, los bloques se entregan al callback en lugar de almacenarse en `Response::body`. |
| `HttpClient::get(url, opts)` | Petición `GET`. |
| `HttpClient::head(url, opts)` | Petición `HEAD` (solo cabeceras, sin descargar cuerpo). |
| `HttpClient::post(url, body, contentType, opts)` | Petición `POST`. |
| `HttpClient::put(url, body, contentType, opts)` | Petición `PUT`. |
| `HttpClient::del(url, opts)` | Petición `DELETE`. |
| `HttpClient::getStream(url, onChunk, onProgress, opts)` | Descarga en streaming sin acumular el contenido completo en memoria. |
| `fetch(url, opts)` | Atajo global equivalente a `HttpClient(opts).get(url)`. |
| `fetchText(url, opts)` | Devuelve `std::optional<std::string>` con el cuerpo si la respuesta fue exitosa. |
| `fetchBytes(url, opts)` | Devuelve `std::optional<std::vector<uint8_t>>` con los bytes si fue exitosa. |
| `head(url, opts)` / `post(url, body, contentType, opts)` | Atajos globales para `HEAD` y `POST`. |

---

## 4. Módulo `download` (Descargas, trozos paralelos y gestor de cola)

El módulo de descargas está dividido en responsabilidades separadas: tipos (`types.hpp`), manejador de tarea (`task.hpp`), estrategias síncronas/asíncronas (`strategies.hpp`) y gestor de cola concurrente (`manager.hpp`).

### Tipos de progreso y configuración (`net/download/types.hpp`)

- **`DownloadState`**: `Pending`, `Running`, `Completed`, `Failed`, `Cancelled` (convertible con `downloadStateToString`).
- **`DownloadProgress`**: instantánea segura para lectura desde cualquier hilo:
  - `downloadedBytes`, `totalBytes` (`0` si es desconocido), `speedBytesPerSec`.
  - `activeChunks`, `completedChunks`, `totalChunks`.
  - `state`, `statusCode`, `error`.
  - `percentage()`: valor en `[0.0, 100.0]`, o `-1.0` si se desconoce `totalBytes`.
  - `etaSeconds()`: tiempo estimado restante en segundos, o `-1.0` si no es calculable.
- **`DownloadOptions`**:
  - `request`: opciones HTTP subyacentes (`RequestOptions`).
  - `enableChunkedParallel` (`true`): habilita la división por rangos en paralelo para archivos grandes.
  - `chunkThresholdBytes` (`2 * 1024 * 1024`, 2 MiB): tamaño mínimo a partir del cual se activa la descarga por trozos.
  - `parallelChunks` (`4`): número máximo de hilos simultáneos para los trozos de una misma descarga.
  - `chunkSizeBytes` (`0`): tamaño fijo por trozo; `0` divide el archivo equitativamente entre `parallelChunks`.
  - `createParentDirs` (`true`): crea automáticamente los directorios padre al guardar en disco.
  - `onProgress`: callback opcional de progreso (`DownloadProgressCallback`).
- **`DownloadResult`**:
  - `success`, `cancelled`, `statusCode`, `url`, `finalUrl`, `filePath`, `data` (`std::vector<uint8_t>`), `totalBytes`, `error`.
  - `ok()`: `true` si la descarga finalizó correctamente sin cancelación ni errores.
  - `asString()`: convierte `data` a `std::string` para lecturas en memoria.

### Cómo funciona la descarga por trozos en paralelo

Cuando `enableChunkedParallel` está activo y el destino es un archivo o memoria:

1. Se envía una petición `HEAD` previa para obtener `Content-Length`, `Accept-Ranges` y la URL final tras redirecciones.
2. Si el servidor declara `Accept-Ranges: bytes` y el tamaño es igual o superior a `chunkThresholdBytes`:
   - Se calculan los rangos de bytes y se lanzan hasta `parallelChunks` trabajadores concurrentes con cabeceras `Range: bytes=inicio-fin`.
   - En descargas a disco se preasigna el tamaño con `ftruncate` y cada trabajador escribe directamente en su desplazamiento mediante `pwrite`, sin mantener el archivo completo en RAM.
   - En descargas a memoria se reserva el buffer una sola vez y cada trabajador escribe en su segmento disjunto.
3. Si el servidor no soporta rangos, no informa el tamaño o rechaza la petición `206 Partial Content`, el motor realiza un fallback automático a descarga en flujo único (`stream_downloader`).

### Funciones de descarga (`net/download/strategies.hpp`)

| Función | Modo | Destino |
| --- | --- | --- |
| `downloadToFile(url, destPath, opts)` | Síncrono | Archivo en disco |
| `downloadToMemory(url, opts)` | Síncrono | Variable (`DownloadResult::data` / `asString()`) |
| `downloadStream(url, onChunk, opts)` | Síncrono | Callback por bloques (`DataCallback`) |
| `downloadToFileAsync(url, destPath, opts)` | Asíncrono | Archivo en disco (devuelve `DownloadTask`) |
| `downloadToMemoryAsync(url, opts)` | Asíncrono | Variable en memoria (devuelve `DownloadTask`) |

### `DownloadTask` (`net/download/task.hpp`)

Representa una descarga en segundo plano y permite consultar su estado desde el hilo principal (por ejemplo, para actualizar una barra de progreso en una TUI):

- `valid()`: indica si la tarea está inicializada.
- `progress()`: devuelve una instantánea `DownloadProgress`.
- `state()` / `isDone()`: consulta de estado actual.
- `cancel()`: solicita la cancelación cooperativa de la descarga y limpia archivos parciales.
- `wait()`: bloquea hasta finalizar y devuelve `DownloadResult`.
- `tryGetResult()`: devuelve `std::optional<DownloadResult>` sin bloquear.

### `DownloadManager` (`net/download/manager.hpp`)

Administra una cola de descargas concurrentes mediante un pool de hilos (`maxConcurrentDownloads`, por defecto `4`). Cada descarga encolada recibe un identificador `DownloadId`.

| Método | Descripción |
| --- | --- |
| `enqueueToFile(url, destPath, opts)` | Encola una descarga a disco. |
| `enqueueToMemory(url, opts)` | Encola una descarga a memoria. |
| `enqueueStream(url, onChunk, opts)` | Encola una descarga en streaming. |
| `getProgress(id)` | Progreso actual de una descarga concreta. |
| `getAllProgress()` | Lista de pares `(DownloadId, DownloadProgress)` de todas las tareas. |
| `getAggregateProgress()` | Progreso global combinado (bytes descargados/totales, velocidad sumada, trozos y estado). |
| `getTask(id)` | Obtiene el manejador `DownloadTask` asociado. |
| `cancel(id)` / `cancelAll()` | Cancela una tarea o todas las pendientes/activas. |
| `waitFor(id)` / `waitAll()` | Espera una tarea específica o todas en orden de inserción. |
| `activeCount()` / `pendingCount()` / `completedCount()` / `isIdle()` | Métricas de estado del gestor. |

---

## 5. Módulo `info` (Diagnóstico e información de red)

Declarado en `net/info/net_info.hpp`. Permite inspeccionar la configuración local, comprobar conectividad y consultar metadatos remotos antes de descargar.

| Función | Retorno | Descripción |
| --- | --- | --- |
| `getHostname()` | `std::string` | Nombre de host del equipo local. |
| `getLocalInterfaces()` | `std::vector<NetworkInterface>` | Interfaces locales con direcciones IPv4/IPv6 y banderas (`isUp`, `isRunning`, `isLoopback`). |
| `resolveHost(host)` | `HostInfo` | Resolución DNS a direcciones IPv4 e IPv6. |
| `pingTcp(host, port, timeoutMs)` | `PingResult` | Mide la latencia en milisegundos de un handshake TCP y devuelve la IP resuelta. |
| `checkConnectivity(host, port, timeoutMs)` | `bool` | Comprueba si hay conectividad TCP hacia un destino (por defecto `1.1.1.1:443`). |
| `probeUrl(url, opts)` | `RemoteInfo` | Ejecuta `HEAD` y devuelve `statusCode`, `finalUrl`, `contentLength`, `contentType`, `acceptsRanges`, `etag`, `lastModified` y cabeceras. |

---

## 6. Ejemplos prácticos

### Leer datos de una URL directamente en una variable

```cpp
#include <iostream>
#include <net/mininet_b.hpp>

int main() {
    if (auto contenido = mininet_b::fetchText("https://example.com/version.txt")) {
        std::cout << "Contenido: " << *contenido << '\n';
    }

    mininet_b::RequestOptions opts;
    opts.headers.set("Authorization", "Bearer TOKEN");
    auto resp = mininet_b::post("https://api.example.com/items", R"({"name":"cb"})", "application/json", opts);
    if (resp.ok()) {
        std::cout << "Respuesta (" << resp.statusCode << "): " << resp.body << '\n';
    }
}
```

### Descargar un archivo grande por trozos en paralelo consultando progreso

```cpp
#include <chrono>
#include <iostream>
#include <net/mininet_b.hpp>
#include <thread>

int main() {
    mininet_b::DownloadOptions opts;
    opts.enableChunkedParallel = true;
    opts.chunkThresholdBytes = 1024 * 1024; // Activar trozos a partir de 1 MiB
    opts.parallelChunks = 4;

    auto task = mininet_b::downloadToFileAsync(
        "https://repo.example.com/paquete-grande.tar.gz",
        "descargas/paquete-grande.tar.gz",
        opts);

    while (!task.isDone()) {
        auto p = task.progress();
        std::cout << "\rProgreso: " << p.percentage() << "% "
                  << "(" << p.completedChunks << "/" << p.totalChunks << " trozos) "
                  << (p.speedBytesPerSec / 1024.0) << " KiB/s" << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    auto res = task.wait();
    std::cout << '\n';
    if (!res.ok()) {
        std::cerr << "Error: " << res.error << '\n';
    }
}
```

### Descargar varios paquetes en paralelo con `DownloadManager`

```cpp
#include <iostream>
#include <net/mininet_b.hpp>
#include <thread>

int main() {
    mininet_b::DownloadManager manager(4);

    auto idManifest = manager.enqueueToMemory("https://repo.example.com/manifest.json");
    auto idPkgA     = manager.enqueueToFile("https://repo.example.com/pkgA.tar.gz", "cache/pkgA.tar.gz");
    auto idPkgB     = manager.enqueueToFile("https://repo.example.com/pkgB.tar.gz", "cache/pkgB.tar.gz");

    while (!manager.isIdle()) {
        auto global = manager.getAggregateProgress();
        std::cout << "\rTotal: " << global.percentage() << "% "
                  << "Activas: " << manager.activeCount() << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    auto manifest = manager.waitFor(idManifest);
    auto pkgA     = manager.waitFor(idPkgA);
    auto pkgB     = manager.waitFor(idPkgB);

    if (manifest.ok() && pkgA.ok() && pkgB.ok()) {
        std::cout << "\nManifiesto leido (" << manifest.asString().size() << " bytes) y paquetes descargados.\n";
    }
}
```

### Procesar una descarga en streaming sin almacenarla completa en RAM

```cpp
#include <iostream>
#include <net/mininet_b.hpp>

int main() {
    size_t totalRecibido = 0;
    auto res = mininet_b::downloadStream(
        "https://repo.example.com/datos.bin",
        [&](const char* data, size_t size) {
            (void)data;
            totalRecibido += size;
            return true; // devolver false cancelaria la descarga
        });

    if (res.ok()) {
        std::cout << "Bytes procesados en streaming: " << totalRecibido << '\n';
    }
}
```

### Revisar información de red y metadatos remotos

```cpp
#include <iostream>
#include <net/mininet_b.hpp>

int main() {
    std::cout << "Host local: " << mininet_b::getHostname() << '\n';

    for (const auto& iface : mininet_b::getLocalInterfaces()) {
        std::cout << "Interfaz " << iface.name
                  << (iface.isUp ? " [UP]" : " [DOWN]") << '\n';
    }

    if (mininet_b::checkConnectivity()) {
        auto info = mininet_b::probeUrl("https://repo.example.com/paquete.tar.gz");
        if (info.ok) {
            std::cout << "Tamano: " << info.contentLength.value_or(0)
                      << " bytes | Soporta rangos: " << (info.acceptsRanges ? "si" : "no") << '\n';
        }
    }
}
```

---

## 7. Consideraciones técnicas

- **Seguridad en hilos**: `DownloadTask::progress()`, `DownloadManager::getProgress()`, `getAllProgress()`, `getAggregateProgress()` y `cancel()` son seguros para invocarse desde cualquier hilo (como el bucle de eventos de `cbitui`). Los callbacks `onProgress` se serializan internamente mediante un mutex por tarea.
- **Limpieza en cancelaciones o errores**: si una descarga a archivo falla o se cancela a mitad de transferencia, el archivo parcial se elimina automáticamente del disco.
- **Destrucción segura**: destruir un `DownloadManager` o la última referencia a un `DownloadTask` solicita la cancelación de las transferencias pendientes y espera a que sus hilos finalicen de forma ordenada antes de liberar recursos.
- **TLS / HTTPS**: la verificación de certificados y nombre de host está habilitada por defecto (`RequestOptions::verifyTls = true`) utilizando el almacén de certificados del sistema. Solo debe desactivarse en entornos de prueba controlados.
- **Conexiones y señal `SIGPIPE`**: los envíos TCP utilizan `MSG_NOSIGNAL` para evitar terminaciones inesperadas por `SIGPIPE` cuando un servidor cierra la conexión de forma abrupta.
