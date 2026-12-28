*This project has been created as part of the 42 curriculum by clumertz, frnicola, adpinhei.*

# Webserv

## Description

Webserv is a C++98 implementation of an HTTP server developed as part of the
42 curriculum. Its purpose is to explore how a web server accepts concurrent
clients, parses HTTP requests, selects configured resources, executes CGI
programs, and produces valid HTTP responses without blocking on network or CGI
I/O.

The server is designed to serve static websites, accept file uploads, execute
at least one CGI type, and support the `GET`, `POST`, and `DELETE` methods. Its
behavior is controlled through a configuration file inspired by the `server`
section of NGINX configuration.

## Architecture

The project is divided into eight components with explicit responsibilities and
interfaces.

### Configuration

Parses and validates the configuration file and produces the server and route
settings consumed by the remaining components.

### Network

Creates listening sockets, accepts clients, manages connection buffers, and
performs non-blocking socket reads and writes after readiness notification.

### Event Loop

Uses one `poll()` call, or an equivalent mechanism, to monitor listening
sockets, connected clients, and CGI pipes and dispatch their readiness events.

### HTTP

Incrementally parses request lines, headers, Content-Length bodies, and
chunked bodies and produces a structured HTTP request or a parsing error.

### Routing

Selects the applicable server and route and determines whether a request
requires a redirect, filesystem operation, CGI execution, or error response.

### Filesystem

Safely resolves request paths, serves static files, handles directory indexes
and listings, stores uploads, and performs permitted deletions.

### CGI

Prepares CGI environments, creates pipes, launches CGI processes, manages
their non-blocking input and output, and cleans up child processes and
resources.

### Responses

Builds and serializes successful HTTP responses, redirects, headers, bodies,
and default or configured error pages.

### Request flow

```text
Client
  |
  v
Network <----> Event Loop
  |
  v
HTTP
  |
  v
Routing
  |------------------|
  v                  v
Filesystem          CGI <----> Event Loop
  |                  |
  |------------------|
          |
          v
      Responses
          |
          v
       Network
          |
          v
        Client
```

Configuration supplies startup and route settings to Network, HTTP, Routing,
Filesystem, CGI, and Responses. Components communicate through explicit data
models such as HTTP requests, routing results, operation results, and HTTP
responses rather than accessing each other's internal state.

## Instructions

From the repository root, build the server with:

```bash
make
```

Start the server by passing the path to a configuration file:

```bash
./WebServer config_files/standard.config
```

The configuration file is optional: without it, the server uses
`config_files/standard.config`, which listens on `127.0.0.1:8080`.

Leave the server running and test it from a second terminal:

```bash
curl -i http://127.0.0.1:8080/
```

Press `Ctrl+C` in the server terminal to stop it.

## Resources

### HTTP and CGI specifications

- [RFC 9110 - HTTP Semantics](https://www.rfc-editor.org/rfc/rfc9110.html)
- [RFC 9112 - HTTP/1.1](https://www.rfc-editor.org/rfc/rfc9112.html)
- [RFC 1945 - HTTP/1.0](https://www.rfc-editor.org/rfc/rfc1945.html)
- [RFC 3875 - CGI Version 1.1](https://www.rfc-editor.org/rfc/rfc3875.html)
- [RFC 3986 - Uniform Resource Identifier Syntax](https://www.rfc-editor.org/rfc/rfc3986.html)
- [RFC 7578 - multipart/form-data](https://www.rfc-editor.org/rfc/rfc7578.html)

### Supporting references

- [NGINX documentation](https://nginx.org/en/docs/)
- [poll(2) - Linux manual page](https://man7.org/linux/man-pages/man2/poll.2.html)
- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- [Writing an Nginx-like web server from scratch in C++](https://www.alimnaqvi.com/blog/webserv)

### Use of AI

We used AI tools, ChatGPT and Claude, in three roles:

- **Bug fixing:** finding, reproducing, and fixing bugs.
- **Project management:** interpreting the subject, proposing component
  boundaries, and organizing the tasks in the GitHub Project.
- **Final review:** reviewing the finished work against the subject before
  delivery.

The team checked every AI suggestion against the project subject. Every team
member fully understands the implementation and can maintain it.
