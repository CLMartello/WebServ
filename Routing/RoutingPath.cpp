#include "Routing.hpp"
#include "../EventLoop/ClientRequest.hpp"
#include <cstdlib>
#include <cctype>

static bool isUnreserved(char c)
{
    return (std::isalnum(static_cast<unsigned char>(c))
        || c == '-' || c == '.' || c == '_' || c == '~');
}

// Decodes only the escapes of unreserved characters ("%2E" -> ".",
// "%63" -> "c"); the others stay encoded, so later decoding is not
// applied twice. An encoded '/', "%00" or a broken escape fails.
static bool decodeUnreserved(const std::string& raw, std::string& out)
{
    out.clear();
    for (size_t i = 0; i < raw.size(); i++)
    {
        if (raw[i] != '%')
        {
            out += raw[i];
            continue;
        }
        if (i + 2 >= raw.size() || !std::isxdigit(static_cast<unsigned char>(raw[i + 1]))
            || !std::isxdigit(static_cast<unsigned char>(raw[i + 2])))
            return (false);
        char hex[3] = {raw[i + 1], raw[i + 2], '\0'};
        char c = static_cast<char>(std::strtol(hex, NULL, 16));
        if (c == '/' || c == '\0')
            return (false);
        out += isUnreserved(c) ? std::string(1, c) : raw.substr(i, 3);
        i += 2;
    }
    return (true);
}

// "//a/./b/" -> "/a/b/". Empty and "." segments go away, ".." fails.
// A trailing '/' (or "/.") is kept: it marks a directory.
static bool joinSegments(const std::string& path, std::string& out)
{
    std::string segment;

    out.clear();
    for (size_t i = 0; i <= path.size(); i++)
    {
        if (i < path.size() && path[i] != '/')
        {
            segment += path[i];
            continue;
        }
        if (segment == "..")
            return (false);
        if (!segment.empty() && segment != ".")
            out += "/" + segment;
        segment.clear();
    }
    std::string last = path.substr(path.find_last_of('/') + 1);
    if (out.empty())
        out = "/";
    else if (last.empty() || last == ".")
        out += "/";
    return (true);
}

// Locations, CGI and files must all see the same path; otherwise
// "/%63gi-bin/x.py" or "//cgi-bin/x.py" skip the /cgi-bin location
// and the script is served as a static file. Bad paths get a 400.
bool Routing::cleanRequestPath(ClientRequest& client, const ServerConfig& serverConfig)
{
    HttpRequest& request = client.getHttpRequest();
    std::string decoded;
    std::string clean;

    if (decodeUnreserved(request.getPath(), decoded) && joinSegments(decoded, clean))
    {
        request.setPath(clean);
        return (true);
    }
    routeErrorHandler(client.getHttpResponse(), 400, request, std::vector<std::string>(), serverConfig);
    return (false);
}
