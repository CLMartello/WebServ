# Webserv Architecture & Study Guide

A top-down technical reference for the `webserv` repository—progressing from high-level system design and data flow down to module-level state machines, system calls, and implementation decisions.

---

## Table of Contents

1. [High-Level Overview & Design Philosophy](#1-high-level-overview--design-philosophy)
2. [System Architecture & End-to-End Request Lifecycle](#2-system-architecture--end-to-end-request-lifecycle)
3. [Mid-Level: Module Dependencies & Shared Data Contracts](#3-mid-level-module-dependencies--shared-data-contracts)
4. [Low-Level Module Deep Dive](#4-low-level-module-deep-dive)
   - [4.1 Build System & Entry Point (`Makefile`, `main.cpp`)](#41-build-system--entry-point-makefile-maincpp)
   - [4.2 Server Configuration (`Server_Configuration/`)](#42-server-configuration-server_configuration)
   - [4.3 Network Layer (`Network/`)](#43-network-layer-network)
   - [4.4 Event Loop (`EventLoop/`)](#44-event-loop-eventloop)
   - [4.5 HTTP Request Parser (`HTTP/`)](#45-http-request-parser-http)
   - [4.6 Routing (`Routing/`)](#46-routing-routing)
   - [4.7 File System (`FileSystem/`)](#47-file-system-filesystem)
   - [4.8 CGI Execution (`Cgi/`)](#48-cgi-execution-cgi)
   - [4.9 HTTP Responses (`Responses/`)](#49-http-responses-responses)
5. [Cross-Cutting Engineering Decisions](#5-cross-cutting-engineering-decisions)
6. [Current Integration Status & Known Gaps](#6-current-integration-status--known-gaps)
7. [Study & Evaluation Q&A Checklist](#7-study--evaluation-qa-checklist)

---

## 1. High-Level Overview & Design Philosophy

**Webserv** is an HTTP/1.1 server written in **strict C++98** (`-std=c++98 -Wall -Wextra -Werror`) using only the C++98 standard library and POSIX system calls (no external libraries such as Boost or libevent).

### Core Goals
- Serve static files, directory indexes, and auto-generated directory listings (`GET`).
- Accept client file uploads (`POST`) and file deletions (`DELETE`).
- Execute dynamic scripts via **CGI/1.1** (`fork` + `pipe` + `execve`).
- Support multiple virtual hosts (`server` blocks), custom error pages, HTTP redirections (`return`), body-size limits (`client_max_body_size`), and chunked transfer encoding (`Transfer-Encoding: chunked`).
- Handle many concurrent clients **inside a single process** without ever blocking on a slow client, a large upload, or a hung CGI process.

### Architectural Pillars
1. **Single-Process Reactor Pattern (`poll`):** One central event loop monitors every file descriptor—listening sockets, connected client sockets, and CGI stdin/stdout pipes. Instead of spawning a thread or `fork()` per client, concurrency is achieved by multiplexing non-blocking I/O events.
2. **Modular Separation by Pipeline Stage:** The codebase is divided into **eight modules** (`Server_Configuration`, `Network`, `EventLoop`, `HTTP`, `Routing`, `FileSystem`, `Cgi`, `Responses`). Each module owns a distinct responsibility and communicates through explicit data structures rather than reaching into another module's internals.
3. **Fail-Fast Configuration, Resilient Runtime:** Configuration errors are fatal at startup (exceptions thrown before any socket is bound). Once the server is running, malformed HTTP requests, missing files, invalid uploads, or crashing/hanging CGI scripts must produce proper HTTP error responses (`4xx`/`5xx`) without crashing the server or affecting other clients.
4. **Strict Resource Hygiene:** Every heap allocation, file descriptor, and child process must be deterministically cleaned up (zero memory leaks, zero FD leaks, zero zombie processes).

---

## 2. System Architecture & End-to-End Request Lifecycle

### Startup Phase (Synchronous, Before Event Loop)

```text
  config file (.config)
          |
          v
  [Server_Configuration]  readFile -> tokenize -> ParserConfig -> validateAllServers
          |
          |  std::vector<ServerConfig>
          v
      [Network]           NetworkManage::initialize() -> ListeningSocket::initialize()
          |               (socket -> SO_REUSEADDR -> O_NONBLOCK -> bind -> listen)
          |
          |  std::vector<ListeningSocket>
          v
     [EventLoop]          ElentLoop::acceptPoll() -> enters infinite poll() loop
```

### Runtime Phase (Non-Blocking Event-Driven Loop)

```text
                          +-------------------------------------+
                          |       EventLoop (single poll())     |
                          +-------------------------------------+
                           /        |                |         \
              POLLIN      /   POLLIN|POLLOUT   POLLOUT|POLLIN   \  timeout
          (listen sock)  /   (client sock)       (CGI pipes)     \
                        v           |                |            v
                accept() ->         |                |       tryFinish(now)
              new ClientRequest     v                |       -> 504 if hung
                              [HTTP Parser]          |
                             (incremental FSM)       |
                                    |                |
                              HttpRequest            |
                                    v                |
                                [Routing]            |
                       (longest prefix + method)     |
                      /         |         |          |
           redirect /    static | upload  | CGI      |
           / error /      / del |         |          |
                  v             v         v          |
            [Responses]   [FileSystem]  [Cgi] <------+
                  \             |         /
                   \            |        /
                    v           v       v
                 Serialized HTTP/1.1 response
                            |
                            v
                 [EventLoop -> Client Socket]
```

### Why This Pipeline Matters
- **TCP is a byte stream, not a message stream.** A single HTTP request can arrive split across 10 `recv()` calls, or two pipelined requests can arrive in a single `recv()`. Therefore, `EventLoop` feeds raw bytes incrementally into `HTTP::Parser` until it signals `COMPLETE` or `ERROR`.
- **CGI processes run asynchronously.** A CGI script might take seconds to compute or receive a 1 MB POST body that exceeds the kernel's 64 KB pipe buffer. Blocking on `write()` or `read()` would freeze every other connected client, so CGI stdin and stdout pipes must also be non-blocking FDs registered in the same `poll()` loop.

---

## 3. Mid-Level: Module Dependencies & Shared Data Contracts

### Module Dependency Graph

```text
                Server_Configuration
               /    |     |      \   \
              v     v     v       v   v
          Network Routing FileSystem  |
             |       |      ^     |   |
             |       |      |     v   |
             |       |      +--- Cgi  |
             |       v                |
             |   Responses            |
             |       ^                |
             v       |                |
          EventLoop <+--- HTTP -------+
```

- **`Server_Configuration`** is the foundational dependency: it depends on no other project module and supplies read-only configuration models to all other layers.
- **`FileSystem`** depends only on `Server_Configuration`.
- **`Cgi`** depends on `Server_Configuration` and reuses `FileSystem`'s `FileResult` and `getPathType()`.
- **`HTTP`** parses raw bytes into `HttpRequest` and currently references `Responses` and `Routing`.
- **`Routing`** inspects `HttpRequest` and `LocationConfig` to select an action and trigger `Responses` (or delegate to `FileSystem`/`Cgi`).
- **`Network`** turns `ServerConfig` interfaces into bound `ListeningSocket` descriptors.
- **`EventLoop`** ties everything together: it owns the `pollfd` table, `NetworkManage`, and per-client `ClientRequest` instances.

### Key Shared Data Contracts

| Type | Defined In | Purpose |
| :--- | :--- | :--- |
| `struct _interfaceStruct` | `Server_Configuration/includes/ServerConfig.hpp` | `{ std::string _host; int _port; }` — consumed by `Network` to bind sockets. |
| `class ServerConfig` | `Server_Configuration/includes/ServerConfig.hpp` | Per-server config: interfaces, root, server name, `maxBodySize` (default 1 MB), error pages, locations. Provides `findLocation(uri)` and `getRootFor(loc)`. |
| `class LocationConfig` | `Server_Configuration/includes/LocationConfig.hpp` | Per-route config: path, optional root override, allowed methods, index files, autoindex flag, upload dir, redirect code/target, CGI extension-to-interpreter map. |
| `class HttpRequest` | `HTTP/HttpRequest.hpp` | Structured request: method, target, HTTP version, parsed path/query, headers vector, body, `closeConnection` flag. |
| `struct ParseResult` | `HTTP/HttpTypes.hpp` | `{ parsingStatus _parsingStatus; int _errorStatusCode; }` (`INCOMPLETE`, `COMPLETE`, `ERROR`). |
| `struct FileResult` | `FileSystem/FileSystem.hpp` | `{ int status; std::string body; std::string contentType; std::string location; std::vector<std::pair<std::string, std::string> > headers; }` — unified result produced by both `FileSystem` and `Cgi`. |
| `struct CgiRequest` | `Cgi/Cgi.hpp` | Input DTO for CGI execution: request headers map, method, `scriptName`, `scriptPath`, query, body, `remoteAddr`, `serverName`, `serverPort`. |
| `class ClientRequest` | `EventLoop/ClientRequest.hpp` | Per-connection bundle holding client FD (`_id`), `pollfd`, `Parser`, `HttpRequest`, `Routing`, and `HttpResponse`. |

---

## 4. Low-Level Module Deep Dive

### 4.1 Build System & Entry Point (`Makefile`, `main.cpp`)

- **Compiler & Flags:** `c++ -Wall -Wextra -Werror -std=c++98 -I ./`
- **Build Layout:** Compiles all module `.cpp` files into mirrored paths under `build/` and links the executable `WebServer`. Provides `make`, `make clean`, `make fclean`, `make re`, `make run`, `make valgrind`, and `make fsa` (AddressSanitizer).
- **Entry Point (`main.cpp`):**
  - Preserves the production server bootstrap (currently commented out while modules finish integration):
    1. `getAllServers(argv[1])` parses and validates the config file.
    2. `NetworkManage(Servers).initialize()` creates and binds all listening sockets.
    3. `ElentLoop(Servers, Network).acceptPoll()` runs the server forever.
  - Currently runs an 84-case automated test suite covering `Server_Configuration`, `FileSystem`, and `Cgi` (with visible fixtures under `www/`).

---

### 4.2 Server Configuration (`Server_Configuration/`)

**Files:** `Token.{hpp,cpp}`, `LocationConfig.{hpp,cpp}`, `ServerConfig.{hpp,cpp}`, `ParserConfig.{hpp,cpp}`, `Configuration.{hpp,cpp}`.

#### 3-Stage Processing Pipeline (`getAllServers()`)
1. **File Reading & Lexing (`Token.cpp`):**
   - `readFile()` calls `stat()` first to reject missing files or non-regular files (e.g., passing a directory as a config file).
   - `tokenize()` performs a single linear scan tracking 1-based line numbers for accurate error messages.
   - Splits input on strict whitespace (`' '`, `'\t'`, `'\r'`, `'\v'`, `'\f'`, `'\n'`), skips `#` comments to end-of-line, and emits `{`, `}`, and `;` as standalone punctuation tokens (allowing compact syntax like `location /test{methods GET;}`).
   - Pre-reserves `tokens.reserve(content.size() / 6)` to reduce vector reallocations.
2. **Recursive-Descent Parsing (`ParserConfig.cpp`):**
   - Grammar: one or more `server { <server-directive | location <path> { <location-directive> }> }` blocks.
   - `collectDirective()` centralizes reading a directive name, collecting arguments up to `;`, and catching missing semicolons before `{` or `}`.
   - **Overflow-safe numeric parsing (`parseStrictSizeT`):** All numeric directives (`listen` port `1..65535`, `client_max_body_size` with optional `K`/`M`/`G` multiplier, `error_page` `400..599`, `return` `300..399`) share one helper that checks `val > (maxVal - digit) / 10` *before* multiplying—preventing unsigned integer wraparound in C++98.
   - **Duplicate & format enforcement:** Rejects duplicate `root`, `server_name`, `client_max_body_size`, duplicate methods in one line (`methods GET GET;`), repeated `methods` directives in one location (`methods GET; methods POST;`), unsupported methods (only `GET`, `POST`, `DELETE`), invalid `autoindex` values, and bare `.` in `cgi_ext`.
   - Every `server` block must have at least one `listen` directive; port-only `listen 8080;` defaults host to `0.0.0.0`.
3. **Semantic & Filesystem Validation (`Configuration.cpp`):**
   - **Per-server (`ValidateSingleServer`):** Uses `std::set` (O(N log N)) to reject duplicate `listen` `host:port` pairs and duplicate `location` paths inside the same server.
   - **Per-location (`validateLocation`):** Requires path to start with `/`. If `return` (redirect) is configured, skips method/root checks (a redirect-only location needs neither). Otherwise verifies non-empty `methods`, checks that the effective `root` (`server.getRootFor(loc)`) and optional `upload_dir` exist and are directories (`S_ISDIR`), and checks that every `cgi_ext` interpreter is an executable regular file (`S_ISREG` + `access(X_OK)`).
   - **Cross-server (`ValidateAcrossServers`):** Uses `std::map<std::pair<name, HostPort>, size_t>` (O(S log S)) to reject two servers binding the same `(host, port, server_name)` tuple, while allowing virtual hosting (same `host:port`, distinct `server_name`).

#### Key Algorithm: `ServerConfig::findLocation(const std::string& uri)`
- Computes `uriLen` up to `?` (zero-copy query stripping).
- Scans `_locations` for the **longest matching prefix** that respects `/` **segment boundaries**:
  - `path == "/"` matches everything, OR
  - `uriLen == pathLen` (exact match), OR
  - `path` ends with `'/'`, OR
  - `uri[pathLen] == '/'`.
- **Why segment-boundary matching is critical:** Without it, `location /uploads` would falsely match `/uploads_evil/file.txt`, granting upload/delete permissions to an unintended URL prefix.

#### Implementation Decisions
- `ServerConfig` and `LocationConfig` implement full **Orthodox Canonical Form** with direct member initializer lists and return `const` references (`getRootFor()`, getters) to avoid copies on the hot request path.

---

### 4.3 Network Layer (`Network/`)

**Files:** `NetworkManage.{hpp,cpp}`, `ListeningSocket/ListeningSocket.{hpp,cpp}`.

#### Socket Initialization Sequence (`ListeningSocket::initialize()`)
1. `socket(AF_INET, SOCK_STREAM, 0)` — creates an IPv4 TCP socket.
2. `setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))` — allows immediate re-binding to a port in `TIME_WAIT` after a server restart.
3. `fcntl(fd, F_SETFL, ... | O_NONBLOCK)` — makes `accept()` non-blocking so the event loop never stalls if a pending connection resets before `accept()`.
4. Configures `sockaddr_in` (`AF_INET`, `htons(port)`, `inet_pton(host)`).
5. `bind(fd, ...)` — binds socket to the configured IP and port.
6. `listen(fd, SOMAXCONN)` — transitions socket to passive listening mode with kernel max backlog.

#### `NetworkManage`
- Iterates over every `ServerConfig` and every `_interfaceStruct` in `getInterfaces()`, initializes a `ListeningSocket`, attaches the `ServerConfig`, and stores it in `_listeningSockets`.

#### Architectural Notes / Trade-Offs
- `ListeningSocket` currently copies `_fd` by value and has an empty destructor (`~ListeningSocket()` does not `close(_fd)`), which prevents premature close during `std::vector` copies/reallocations—meaning FD lifetime must be managed centrally at shutdown.
- **Virtual hosting caveat:** Because `NetworkManage::initialize()` binds one socket per `(server, interface)`, two `ServerConfig` blocks sharing `127.0.0.1:8080` with different `server_name` values will currently fail on the second `bind()` with `EADDRINUSE`. Production virtual hosting requires deduplicating sockets by `(host, port)` and selecting the `ServerConfig` later via the HTTP `Host` header.

---

### 4.4 Event Loop (`EventLoop/`)

**Files:** `EventLoop.{hpp,cpp}`, `EventLoopPoll.cpp`, `ClientRequest.{hpp,cpp}`.

#### Data Structures
- `_fdsPoll` (`std::vector<pollfd>`): Contiguous array passed directly to `poll(&_fdsPoll[0], _fdsPoll.size(), ...)`. The first `serversCount` entries are listening sockets; indices `>= serversCount` are client sockets.
- `_clientsRequest` (`std::vector<ClientRequest>`): Stores per-connection state indexed by client FD (`_id`). Each `ClientRequest` embeds its own `Parser`, `HttpRequest`, `Routing`, and `HttpResponse`.

#### Loop Execution (`ElentLoop::acceptPoll()`)
1. `createPoll()` populates `_fdsPoll` with all listening sockets watching `POLLIN` and records `serversCount`.
2. Enters `while (true)`:
   - Calls `poll(&_fdsPoll[0], _fdsPoll.size(), -1)`.
   - Loops over `_fdsPoll`:
     - If `revents & POLLIN`:
       - `i < serversCount` → `acceptConnectionWithPoll(fd)`: calls `accept()`, sets `O_NONBLOCK`, appends new `pollfd` to `_fdsPoll` and new `ClientRequest` to `_clientsRequest`.
       - `i >= serversCount` → `readClientWithPoll(fd)` → `accionForRead(fd)`: performs one `recv(4096)` and passes the buffer to `client.getParser().parse(buffer, bytes)`.
     - If `i >= serversCount` and `revents & (POLLERR | POLLHUP | POLLNVAL)` → closes FD and erases from `_fdsPoll`.
   - On `bytes == 0` (client EOF), closes the client FD and removes it from `_fdsPoll`.

#### Integration Contract for Non-Blocking Writes & CGI
In the full architecture, `EventLoop` also needs to:
- Register outgoing client responses with `POLLOUT` and drain per-client send buffers incrementally instead of calling `send()` directly inside `POLLIN`.
- Register active `Cgi` pipes (`cgi.getWriteFd()` with `POLLOUT`, `cgi.getReadFd()` with `POLLIN`), call `onWritable()`/`onReadable()`, and run `poll()` with a finite timeout (e.g., 100–500 ms) so `cgi.tryFinish(time(NULL))` enforces CGI timeouts even when no socket traffic occurs.
- Ignore `SIGPIPE` (`signal(SIGPIPE, SIG_IGN)`) so writing to a disconnected peer returns `-1` instead of terminating the process.

---

### 4.5 HTTP Request Parser (`HTTP/`)

**Files:** `HttpTypes.hpp`, `HttpRequest.{hpp,cpp}`, `Parser.{hpp,cpp}`, `ParserUtils.{hpp,cpp}`.

#### Incremental 8-State Machine (`Parser::State`)

```text
  REQUEST_LINE ---> HEADERS --(no body)----------> FINISHED
                       |
                       +--(Content-Length > 0)---> FIXED_BODY -----> FINISHED
                       |
                       +--(Transfer-Encoding: chunked)
                                  |
                                  v
                             CHUNK_SIZE <---(CRLF)--- CHUNK_BODY
                               |    |                      ^
                        (size>0)    (size==0)              |
                               |       |                   |
                               +-------+-------------------+
                                       v
                            (CRLF -> FINISHED | else -> TRAILERS -> FINISHED)

  (Any validation failure from any state transitions to FAILED with _errorStatusCode)
```

#### Step-by-Step Parsing Logic
1. **Buffering:** `parse(bytes, size)` appends incoming TCP bytes to `_incompleteBuffer` and loops while state transitions make progress. When `extractLine()` cannot yet find `\r\n` (`CRLF`), it returns `false` and pauses—returning `INCOMPLETE` to `EventLoop` until more bytes arrive.
2. **`REQUEST_LINE`:** Splits `<method> <target> <version>` on spaces.
   - Validates token characters (`isValidChars`); rejects unsupported methods with `501 Not Implemented`.
   - Validates target starts with `/`, `http://`, or `https://` (`400` otherwise).
   - Validates `HTTP/x.y` format (`400`) and enforces `HTTP/1.1` (`505 HTTP Version Not Supported` for other versions).
3. **`HEADERS`:** Extracts `Name: Value` pairs, trims OWS (`' '`, `'\t'`), rejects control characters (`< 32` except tab, or `127`).
   - Requires `Host` header (`400` if missing on blank line).
   - Enforces mutual exclusion between `Content-Length` and `Transfer-Encoding` (`400` if both or repeated—prevents HTTP request smuggling!).
   - Rejects unsupported transfer codings (`gzip`, `compress`, `deflate`) with `501`; requires `chunked`.
   - Rejects bodies exceeding `_maximumBodySize` with `413 Payload Too Large`.
4. **`FIXED_BODY`:** Waits until `_incompleteBuffer.length() >= _contentLength`, moves exact bytes into `HttpRequest`, erases them from `_incompleteBuffer` (preserving any pipelined next request), and transitions to `FINISHED`.
5. **`CHUNK_SIZE` / `CHUNK_BODY` / `TRAILERS`:** Parses hexadecimal chunk lengths via `strtol(..., 16)`, tracks cumulative `_bodyBytesReceived` against `_maximumBodySize` (`413`), consumes chunk payloads + trailing `\r\n`, and optionally consumes trailing headers after the `0`-size chunk.
6. **`HttpRequest`:** Normalizes absolute-form targets (`http://host/a?b=1` → `_path = "/a"`, `_query = "b=1"`) and inspects `Connection` headers for `close` to set `_closeConnection`.

---

### 4.6 Routing (`Routing/`)

**Files:** `Routing.{hpp,cpp}`.

#### Decision Precedence (`Routing::route()`)
Given an `HttpRequest` and a server's `std::vector<LocationConfig>`:
1. **Path matching (`matchPath`):** Longest-prefix match with `/` segment-boundary check. If no location matches → `404 Not Found`.
2. **Redirection check:** If the matched location defines a `return` code and target → `_action = "REDIRECT"` and invokes `HttpResponse::setHttpRedirectResponse()`.
3. **Method check (`matchMethod`):** If request method is not in `location.getMethods()` → `405 Method Not Allowed`, automatically populating the required HTTP `Allow: GET, POST, ...` header.
4. **CGI detection (`defineCGI`):** Extracts the extension from the last `.` in `_requestPath` and checks `location.getCgi()`. If matched → `_action = "CGI"`.
5. **Filesystem action (`defineAction`):** Maps `POST` → `"UPLOAD"`, `DELETE` → `"DELETE"`, `GET` → `"STATIC"`.

---

### 4.7 File System (`FileSystem/`)

**Files:** `FileSysInterface.{hpp,cpp}`, `FileSystem.{hpp,cpp}`.

#### Entry Point (`handleFileRequest()`)
Accepts `(ServerConfig, method, uri, body)` and returns a `FileResult`:
1. Resolves location via `server.findLocation(uri)` (`404` if none).
2. Handles location redirects immediately (`loc->getRedirectCode() != 0`).
3. Enforces allowed methods (`405`).
4. Resolves and sanitizes the filesystem path via `buildPath()` (`400` if malformed or unsafe).
5. Dispatches by method:
   - **`POST`:** Strips location prefix and `?query`, strips one leading `/`, percent-decodes filename, calls `uploadFile()`, and sets `res.location` on both `201 Created` and `200 OK`.
   - **`GET`:** Classifies path via `getPathType()` (`404`/`403` on missing/forbidden/special), then calls `serveDirectory()` or `serveFile()`.
   - **`DELETE`:** Rejects directories (`403`) and calls `deleteFile()`.

#### Security & Reliability Mechanics
- **Path traversal defense (`buildPath`, `urlDecode`, `hasDotDot`):**
  - Splits `?query` before decoding.
  - `urlDecode()` casts bytes to `unsigned char` before `std::isxdigit()` (preventing signed-char UB), rejects truncated `%` escapes and `%00` null bytes (preventing C-string truncation attacks).
  - `hasDotDot()` inspects every `/`-delimited segment *after* decoding, blocking both `/../secret` and `/%2e%2e/secret` while permitting benign names like `/..foo`.
  - Strips trailing `/` from `root` before joining `root + decoded` to avoid double slashes (`//`).
- **Directory serving (`serveDirectory`):**
  - Splits `uri` into `uriPath` and `querySuffix` before checking trailing `/`. Redirects `/dir?a=1` → `301 /dir/?a=1` (preserving query parameters) and handles empty URI safely without out-of-bounds access.
  - Checks configured `index` files in order; falls back to autoindex HTML if `autoindex on`, else `403`.
  - Autoindex sorts entries (`entryLess`: directories first, then alphabetical), applies `htmlEscape()` to visible text (XSS protection) and `urlEncode()` to `href` attributes (handles spaces, `#`, `&`, `<`, `>`).
- **Safe binary file reading (`readFileBinary`):**
  - Reads in 4 KB chunks via `file.read()` and checks `file.bad()`.
  - **Why not `ostringstream << file.rdbuf()`?** On Linux `libstdc++`, reading via `file.rdbuf()` bypasses `std::ifstream`'s `iostate`, leaving `file.bad()` false even when `read()` fails with `EISDIR` on a directory. Using `file.read()` + `file.bad()` succeeds on 0-byte regular files and cleanly fails on directories or I/O errors.
- **Uploads (`uploadFile`) & Deletions (`deleteFile`):**
  - `uploadFile()` validates the filename (no `/`, `.`, `..`, `\0`, or empty), checks `stat()` to reject directories/special files (`403`), opens with `std::ios::trunc` to allow overwriting existing regular files (`200` on overwrite, `201` on creation), and calls `unlink()` to remove any partial file if `out.fail()`.
  - `deleteFile()` explicitly calls `stat()` and rejects `S_ISDIR` with `403` before invoking `unlink()`, returning `204` on success, `404` on `ENOENT`, `403` on permission errors.
- **MIME lookup (`getContentType`):** Lazily initializes a `static std::map` once (`if (types.empty())`), lowercases the extension after the last `/` and `.`, and falls back to `application/octet-stream`.

---

### 4.8 CGI Execution (`Cgi/`)

**Files:** `Cgi.{hpp,cpp}`.

#### Class `Cgi` Non-Blocking Lifecycle

```text
  Cgi(loc, req, clientFd)
          |
          v
       start() ----(invalid script/interpreter)----> _done = true (404/403/500/502)
          |
          |  pipe(inPipe), pipe(outPipe)
          |  fcntl(O_NONBLOCK + FD_CLOEXEC on parent ends)
          |  fork()
          |    ├─ Child: SIGPIPE=DFL -> dup2(0,1) -> close(3..1023)
          |    |         -> chdir(scriptDir) -> execve(interpreter, [interp, scriptFile]) -> _exit(127)
          |    └─ Parent: close child ends; close inPipe[1] immediately if body empty
          v
  EventLoop poll() loop:
    - POLLOUT on getWriteFd()  --> onWritable()  [max 1 write(), tracks _inputOffset, closes on completion/err]
    - POLLIN/HUP on getReadFd()--> onReadable()  [max 1 read(4096), appends _output; on EOF closes & sets _eofReached]
    - Periodic tick            --> tryFinish(now)
                                     ├─ if (now - _start >= CGI_TIMEOUT) -> kill(SIGKILL) + reap -> 504
                                     └─ reapChild(WNOHANG) -> finalizeIfReady()
          |
          |  when BOTH _eofReached && _childReaped:
          v
     parseCgiOutput(_output)  (or 502 if child failed with empty output)
     _done = true
          |
          v
     getResult() / response()   (HTTP/1.1 string with status, headers, Set-Cookie, Content-Length, body)
```

#### Critical Implementation Decisions
1. **Non-blocking stdin pipe (`getWriteFd()` / `onWritable()`):** Linux pipes hold ~64 KB. If the parent did a blocking `write()` of a 160 KB POST body before reading stdout, and the CGI echoed output back as it read, both processes would deadlock waiting on full pipes. Multiplexing `POLLOUT` on `_inFd` and `POLLIN` on `_outFd` eliminates deadlocks completely.
2. **Separate EOF and Child-Exit Tracking (`_eofReached` & `_childReaped`):**
   - If the child exits *before* the parent drains buffered stdout, we must keep reading until `read() == 0` instead of finalizing early and truncating the response.
   - If the child closes stdout *before* exiting, `waitpid(..., WNOHANG)` returns `0` without blocking; `tryFinish(now)` keeps reaping non-blockingly on subsequent ticks (or kills it at `CGI_TIMEOUT`).
3. **`chdir(scriptDir)` before `execve()`:** Required by the 42 subject so CGI scripts using relative paths (e.g., `open("data.txt")`) resolve files relative to the script's own directory. `splitScriptPath()` extracts `scriptDir` and `scriptFile` before `fork()` (no heap allocations in the child).
4. **FD & Signal Safety:**
   - Parent ends get `O_NONBLOCK` (`F_SETFL`, no `F_GETFL`) and `FD_CLOEXEC` (`F_SETFD`). Child ends remain blocking because CGI scripts expect standard blocking stdio.
   - Child closes FDs `3..1023` so it cannot inherit listening or client sockets from the server.
   - Parent ignores `SIGPIPE` so writing to a script that exits early returns `-1` instead of crashing the server; child restores `SIG_DFL` before `execve()`.
   - `~Cgi()` calls `abort()`, which closes any open pipes, checks `WNOHANG`, and sends `SIGKILL` + blocking `waitpid` if still alive—guaranteeing zero FD leaks and zero zombies even if a client disconnects mid-CGI.
5. **CGI/1.1 Environment (`buildEnv`) & Output Parsing (`parseCgiOutput`):**
   - Case-insensitively maps `Content-Type` → `CONTENT_TYPE`, skips duplicate `Content-Length` headers (always emitting `CONTENT_LENGTH=<req.body.size()>`), and maps all other headers to `HTTP_<UPPER_SNAKE>`.
   - Supports both `\r\n\r\n` and `\n\n` header/body separators (`502` if missing).
   - Strictly validates `Status:` as 3 digits in `100..599` followed by end-of-line or whitespace (`502` on malformed status).
   - Defaults `Location:` without explicit `Status:` to `302 Found` (RFC 3875 §6.2.3).
   - Preserves all extra headers (such as multiple `Set-Cookie` headers) in `FileResult::headers` and emits them in `Cgi::response()`.
6. **Helper `runCgi()`:** Implemented directly on top of `class Cgi` + a local `poll()` loop, avoiding duplicated `fork`/`pipe` code and serving as a reference driver for `EventLoop`.

---

### 4.9 HTTP Responses (`Responses/`)

**Files:** `HttpResponse.{hpp,cpp}`.

#### Builder Interface
`HttpResponse` builds an HTTP/1.1 response string (`_finalResponse`) from status code, reason phrase, headers vector, and body:
- `setHttpErrorResponse(code, req)` — sets plain-text error body (`"<code> <reason>"`), `Content-Type: text/plain; charset=utf-8`, `Content-Length`, and optional `Connection: close`.
- `setHttpRedirectResponse(req, loc)` — sets status from `loc.getRedirectCode()`, `Location`, `Content-Length: 0`.
- `setHttpUploadResponse(location, req)` — builds `201 Created` with `Location`.
- `setHttpDeleteResponse(req)` — builds `204 No Content`.
- `setHttpStaticResponse(statusCode, contentType, body, req)` — builds response from static file/directory payload.
- `createFinalResponse()` — serializes `HTTP/1.1 <code> <message>\r\n<Header: Value\r\n>\r\n<body>`.

---

## 5. Cross-Cutting Engineering Decisions

| Concern | Design Choice | Rationale |
| :--- | :--- | :--- |
| **C++98 Strictness** | No `auto`, lambdas, `nullptr`, `std::to_string`, range-for, move semantics; space in nested templates (`> >`); explicit `static_cast<unsigned char>` for `<cctype>`. | Mandatory 42 constraint (`-std=c++98 -Wall -Wextra -Werror`) and avoids signed-char UB on x86_64 Linux. |
| **Non-Blocking I/O Discipline** | At most one `read`/`write` per `poll()` readiness event; never loop on `errno == EAGAIN` after `read`/`write`. | Ensures fair scheduling across all clients and adheres strictly to the 42 `webserv` subject. |
| **Zero-Copy / Complexity** | `const std::string&` returns, `tokens.reserve()`, O(N log N) `std::set`/`std::map` validation instead of O(N²) loops, lazy-initialized static MIME table. | Keeps parsing and per-request dispatch fast and memory-efficient. |
| **Defense in Depth** | Path traversal checks after percent-decoding, `%00` rejection, directory guards before `unlink`/`POST`, HTML/URL escaping in autoindex, strict numeric overflow checks, strict CGI `Status` validation. | Prevents security bugs and undefined behavior under hostile or malformed client input. |
| **Resource Safety** | `FD_CLOEXEC`, closing `3..1023` in CGI child, `abort()` in `~Cgi()`, `unlink()` on partial upload failure, Valgrind `--track-fds=yes` verification. | Guarantees zero memory leaks, FD leaks, and zombie processes under both normal and error paths. |

---

## 6. Current Integration Status & Known Gaps

The modules are at two different stages of completion—important context when integrating the full server:

### Hardened & Verified (`Server_Configuration/`, `FileSystem/`, `Cgi/`)
- Pass 84/84 automated tests in `main.cpp` and pass Valgrind with `0 bytes in 0 blocks`, `0 errors`, `0 leaked FDs`, and `0 zombies`.

### Integration Work Remaining (Other Modules & Wiring)
1. **End-to-end wiring:** `HTTP::Parser::parse()` currently creates local `Routing` / `HttpResponse` temporaries instead of returning control cleanly to `EventLoop` (and `Parser::getHttpRequest()` / `resetParser()` are `private`). `Routing` stubs out calls to `FileSystem` and `Cgi`, and `EventLoop::accionForRead()` currently sends a hardcoded `"200 OK"` placeholder.
2. **`EventLoop/` non-blocking compliance:**
   - Needs per-client write buffers driven by `POLLOUT` (currently calls `send()` directly inside `POLLIN`).
   - Needs to erase disconnected clients from `_clientsRequest` (currently only erases from `_fdsPoll`, causing unbounded vector growth).
   - Must not `throw` on per-client `recv()` errors or check `errno` after `recv()`.
   - Needs a finite `poll()` timeout + CGI pipe registration + `SIGPIPE` ignore.
3. **`Network/`:**
   - Deduplicate listening sockets per `(host, port)` so virtual hosts sharing a port don't fail `bind()`.
   - Replace `inet_pton`/`inet_ntop` and `fcntl(F_GETFL)` if the evaluator enforces the strict allowed-function list.
4. **`HTTP/Parser.cpp`:**
   - `parseChunkBody()` needs a buffer-length check (`_incompleteBuffer.size() < _currentChunkSize + 2`) before slicing across split TCP packets.
   - `resetParser()` needs to reset `_contentLength`, `_bodyBytesReceived`, `_currentChunkSize`, `_hasHost`, `_hasContentLength`, `_isChunked` for keep-alive connections.
   - Duplicate `Host` check in `isValidHeaderNameAndValue()` is currently unreachable because of `&& _hasHost == false` in the outer `if`.
   - `_maximumBodySize` should be injected from `ServerConfig::getMaxBodySize()` instead of hardcoded to 1 MB.
5. **`Responses/HttpResponse.cpp`:**
   - Fix `"Content-Type:"` double-colon typo in `setHttpUploadResponse()`.
   - Add status reason strings for `301`, `302`, `403`, `409`, `500`, `502`, `504` (currently defaults to `"OK"` on redirects/static errors).
   - Implement `setHttpCgiResponse()` (or use `Cgi::response()` directly).
6. **`Makefile`:** Rename target to `webserv` (if required by the subject) and add `-MMD -MP` header dependency tracking so editing `.hpp` files triggers automatic recompilation.

---

## 7. Study & Evaluation Q&A Checklist

Use these questions to test your understanding before peer evaluation:

1. **Why use a single `poll()` loop instead of `fork()` per client or threads?**
   - Single-process non-blocking I/O avoids thread-synchronization overhead and process-table exhaustion while multiplexing listening sockets, client connections, and CGI pipes uniformly.
2. **Why must `O_NONBLOCK` be set on sockets AND on CGI parent pipe FDs, but NOT on CGI child stdin/stdout?**
   - The server must never block on slow clients or full 64 KB pipes (large POST bodies). CGI scripts, however, are normal programs (Python/PHP) expecting standard blocking stdin/stdout.
3. **What happens if a client sends a 200 KB POST request to a CGI script and the parent tries to `write()` the entire body before `read()`ing stdout?**
   - Deadlock: the kernel pipe buffer (~64 KB) fills up on stdin while the CGI blocks trying to write to a full stdout pipe. Multiplexing `POLLOUT` (`onWritable`) and `POLLIN` (`onReadable`) in `poll()` prevents this.
4. **Why does `Cgi` track `_eofReached` and `_childReaped` separately?**
   - So the server neither truncates buffered stdout if the child exits early nor blocks in `waitpid(..., 0)` if the child closes stdout before exiting.
5. **Why does `Cgi::start()` call `chdir(scriptDir)` in the child and close FDs `3..1023`?**
   - `chdir()` ensures CGI scripts opening relative file paths find files in the script's directory; closing `3..1023` (plus `FD_CLOEXEC`) ensures the child does not inherit and hold open the server's listening or client sockets.
6. **Why does `ServerConfig::findLocation()` check `/` segment boundaries and strip `?query`?**
   - Stripping `?query` ensures `/uploads?a=1` matches `/uploads`. Checking segment boundaries prevents `/uploads_evil` from matching `/uploads`.
7. **How does `FileSystem` prevent path traversal (`../../etc/passwd`) and XSS in directory listings?**
   - `buildPath()` percent-decodes first (rejecting `%00`), then `hasDotDot()` rejects any `..` path segment (catching both `..` and `%2e%2e`). `serveDirectory()` applies `htmlEscape()` to display text and `urlEncode()` to `href` URLs.
8. **Why does `readFileBinary()` use a `file.read()` loop instead of `ostringstream << file.rdbuf()`?**
   - Reading directly from `file.rdbuf()` does not update `std::ifstream`'s `badbit`, so opening a directory on Linux silently succeeded as an empty file instead of failing on `EISDIR`.
9. **How does HTTP request smuggling happen if a server accepts both `Content-Length` and `Transfer-Encoding: chunked`, and how does `HTTP::Parser` prevent it?**
   - Proxies and origin servers can disagree on message boundaries when both headers appear. `Parser::isValidHeaderNameAndValue()` rejects any request containing both headers (or duplicates of either) with `400 Bad Request`.
10. **What happens when a CGI script hangs forever or crashes before writing headers?**
    - Hang: `tryFinish(now)` detects `now - _start >= CGI_TIMEOUT`, calls `abort()` (`kill(SIGKILL)` + `waitpid` reap + close pipes), and returns `504 Gateway Timeout` with zero zombies or FD leaks.
    - Crash: `waitpid` detects non-zero exit (or `parseCgiOutput` finds no header/body separator) and returns `502 Bad Gateway`.
