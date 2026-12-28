#include "HttpResponse.hpp"

static std::string redirectMessage(int code)
{
    switch (code)
    {
        case 300: return ("Multiple Choices");
        case 301: return ("Moved Permanently");
        case 302: return ("Found");
        case 303: return ("See Other");
        case 304: return ("Not Modified");
        case 307: return ("Temporary Redirect");
        case 308: return ("Permanent Redirect");
        default:  return ("Redirect");
    }
}

// "return <code> <target>;" from the location block.
void HttpResponse::setHttpRedirectResponse(const HttpRequest& request, const LocationConfig& config)
{
    setHttpLocationResponse(config.getRedirectCode(), config.getRedirectTarget(), request);
}

// Any 3xx with a Location header and an empty body (also used for
// "/dir" -> "/dir/").
void HttpResponse::setHttpLocationResponse(int code, const std::string& location, const HttpRequest& request)
{
    _errorStatusCode = code;
    _statusLineMessage = redirectMessage(code);
    setHeader("Location", location);
    setContentLengthAndConnection(request);
}
