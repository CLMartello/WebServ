# Responses User Guide

Responses builds the HTTP status line, headers, and body for the client. The caller can retrieve the serialized bytes for socket output.

## Component Interfaces

```cpp
void setHttpErrorResponse(int errorNumber, const HttpRequest& request);
void setHttpRedirectResponse(const HttpRequest& request,
                             const LocationConfig& config);
void setHttpUploadResponse(std::string location, const HttpRequest& request);
void setHttpDeleteResponse(const HttpRequest& request);
void setHttpStaticResponse(int statusCode, std::string contentType,
                           std::string body, const HttpRequest& request);
const std::string getFinalResponse() const;
```

## Choosing a Builder

- **Error.** Pass the error code. For a `405`, Routing adds `Allow` before calling the builder.
- **Redirect.** Pass the matched location with its redirect code and destination.
- **Upload.** Pass the new resource’s URL for the `Location` header.
- **Delete.** The current builder creates a `204 No Content` response.
- **Static file or autoindex.** Pass the status, content type, and bytes returned by Filesystem.

## Usage Constraints

Use `getFinalResponse()` after the builder runs. Pass the string’s byte count to the socket writer so binary bodies are preserved. The request supplies the connection-close preference.

Builders append to response state. Use a fresh response for each reply until reset handling is in place. CGI response building and configured error pages still need integration.
