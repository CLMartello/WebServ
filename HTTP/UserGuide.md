# HTTP User Guide

HTTP reads request bytes and builds an `HttpRequest` for the connected client. Keep one parser per connection so it can continue when a request arrives over several reads.

## Interface

```cpp
ParseResult parse(ClientRequest& client, const char* bytes, std::size_t size,
                  const std::vector<LocationConfig>& locations);
```

- `client` is the stored client whose parser is being called.
- `bytes` and `size` describe the new bytes received from the socket.
- `locations` comes from the selected server’s `getLocations()`.

## Returned Type

`ParseResult` contains `_parsingStatus` and `_errorStatusCode`.

- `INCOMPLETE` means the same parser needs more bytes.
- `COMPLETE` means the parser saved the request in `client.getHttpRequest()` and called Routing.
- `ERROR` means parsing failed. The parser supplies an HTTP error code and calls the error builder on the client’s response.

The request exposes the method, headers, path, query, body, and close preference through getters. For `/cgi-bin/search.py?q=books`, `getPath()` gives `/cgi-bin/search.py` and `getQuery()` gives `q=books`. The body contains the decoded bytes for a chunked request.

## Usage Constraints

The three-argument overload supplies an empty location vector. Use the four-argument overload for requests that need real routing.

The current parser uses a fixed 1 MiB body limit. The configured server limit and parser reset between requests still need integration.
