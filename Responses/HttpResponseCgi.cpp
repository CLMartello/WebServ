#include "HttpResponse.hpp"
#include "../FileSystem/FileSystem.hpp"

static std::string successMessage(int code)
{
    switch (code)
    {
        case 200: return ("OK");
        case 201: return ("Created");
        case 202: return ("Accepted");
        case 204: return ("No Content");
        case 301: return ("Moved Permanently");
        case 302: return ("Found");
        case 303: return ("See Other");
        case 304: return ("Not Modified");
        case 307: return ("Temporary Redirect");
        case 308: return ("Permanent Redirect");
        default:  return ("");
    }
}

// Headers the server computes itself; the CGI's values are ignored.
static bool isReservedHeader(const std::string& name)
{
    return (strCmpCaseInsensitive(name, "content-length")
        || strCmpCaseInsensitive(name, "connection")
        || strCmpCaseInsensitive(name, "transfer-encoding"));
}

void HttpResponse::setHttpCgiResponse(const FileResult& result, const HttpRequest& request)
{
    _errorStatusCode = result.status;
    _statusLineMessage = successMessage(result.status);
    if (_statusLineMessage.empty())
    {
        _statusLineMessage = "Unknown";
        getErrorMessage(result.status);
    }
    if (!result.contentType.empty())
        setHeader("Content-Type", result.contentType);
    if (!result.location.empty())
        setHeader("Location", result.location);
    for (size_t i = 0; i < result.headers.size(); i++)
    {
        if (!isReservedHeader(result.headers[i].first))
            setHeader(result.headers[i].first, result.headers[i].second);
    }
    setBody(result.body);
    setContentLengthAndConnection(request);
}
