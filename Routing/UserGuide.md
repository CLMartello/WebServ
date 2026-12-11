# Routing User Guide

Routing uses the completed HTTP request and the selected server’s locations to decide which action to take.

## Interface

```cpp
void route(ClientRequest& client, const std::vector<LocationConfig>& config);
```

- `client.getHttpRequest()` provides the parsed request.
- `config` contains the selected server’s locations.
- `client.getHttpResponse()` provides the response object for this client.

## Request Handling

1. Match the longest location prefix that ends at a path boundary. The location `/uploads` matches `/uploads/note.txt`, and `/` serves as a fallback when configured.
2. Build a `404` if no location matches. If the selected location has a redirect, build the redirect using its configured code and target.
3. Check allowed methods. Build a `405` with an `Allow` header if the method is disallowed.
4. Check the requested extension against the selected location’s CGI configuration. Otherwise, send file operations to Filesystem.

## Filesystem Interface

The planned Filesystem interface receives five values from Routing.

| Input | Value |
|---|---|
| `LocationConfig` | The location selected by Routing. |
| `method` | `request.getMethod()` for `GET`, `POST`, or `DELETE`. |
| `path` | `request.getPath()`, which gives the URL path without the query. |
| `query` | `request.getQuery()`, which gives the query without the leading `?`, or an empty string. |
| `body` | `request.getBody()` for `POST`, or an empty string for `GET` and `DELETE`. |

For `GET /images/logo.png?v=2`, Routing passes `/images/logo.png` as the path and `v=2` as the query. Filesystem uses the path for disk lookup and has the query available if it needs to preserve it in a directory redirect.

Routing uses the returned `FileResult` to build a `200` for a file or directory listing, `201` for a created upload, `204` for a deletion, or an error response.

## CGI Interface

The planned CGI interface uses the same basic inputs as Filesystem. It also needs the interpreter selected from the matched location’s CGI configuration and request metadata such as `Content-Type`. Passing the parsed request keeps the method, path, query, body, and headers together.

```cpp
// Proposed interface
void startCgi(ClientRequest& client, const LocationConfig& location,
              const std::string& interpreter);
```

- `client.getHttpRequest()` supplies the parsed request and identifies the client that will receive the reply.
- `location` supplies the settings for resolving the script path.
- `interpreter` is the configured executable for the matched extension.

For `GET /cgi-bin/search.py?q=books`, CGI uses `/cgi-bin/search.py` to resolve the script and sets `QUERY_STRING` to `q=books`. CGI passes the decoded request body to the script’s standard input when a body is present. When the script finishes, CGI supplies its status, headers, and body or an execution error for Responses to handle.

## Usage Constraints

The five-input Filesystem interface is the planned contract for the rewrite. The CGI signature is proposed. CGI dispatch and response handling for Filesystem redirects still need integration.
