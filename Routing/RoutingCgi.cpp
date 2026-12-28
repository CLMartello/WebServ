#include "Routing.hpp"
#include "../EventLoop/ClientRequest.hpp"
#include "FileSystem/FileSystem.hpp"
#include "Cgi/Cgi.hpp"
#include "Server_Configuration/includes/ServerConfig.hpp"

static int getServerPort(const ServerConfig& serverConfig)
{
    const std::vector<_interfaceStruct>& interfaces = serverConfig.getInterfaces();

    if (interfaces.empty())
        return (0);
    return (interfaces[0]._port);
}

static CgiRequest buildCgiRequest(const HttpRequest& request, const LocationConfig& config,
                                  const ServerConfig& serverConfig, const std::string& scriptName,
                                  const std::string& pathInfo)
{
    CgiRequest cgiRequest;
    const std::vector<Header>& headers = request.getHeaders();

    for (size_t i = 0; i < headers.size(); i++)
        cgiRequest.headers[headers[i].name] = headers[i].value;
    cgiRequest.method = request.getMethod();
    cgiRequest.scriptName = scriptName;
    cgiRequest.scriptPath = config.getRoot() + scriptName;
    cgiRequest.pathInfo = pathInfo;
    cgiRequest.query = request.getQuery();
    cgiRequest.body = request.getBody();
    cgiRequest.remoteAddr = "";
    cgiRequest.serverName = serverConfig.getName();
    cgiRequest.serverPort = getServerPort(serverConfig);
    return (cgiRequest);
}

// "/cgi-bin/app.py/a/b" -> script "/cgi-bin/app.py", pathInfo "/a/b".
// The first path segment ending in a configured extension is the script.
bool splitCgiPath(const std::string& path, const std::map<std::string, std::string>& cgi,
                  std::string& script, std::string& pathInfo)
{
    size_t end = 0;

    while (end != std::string::npos)
    {
        end = path.find('/', end + 1);
        std::string candidate = path.substr(0, end);
        size_t dot = candidate.rfind('.');
        size_t slash = candidate.rfind('/');
        if (dot != std::string::npos && (slash == std::string::npos || dot > slash)
            && cgi.count(candidate.substr(dot)))
        {
            script = candidate;
            pathInfo = (end == std::string::npos) ? "" : path.substr(end);
            return (true);
        }
    }
    return (false);
}

// Starts the CGI and attaches it to the client. The EventLoop then
// polls its pipes and builds the response when it finishes.
void Routing::handleCGI(ClientRequest& client, const LocationConfig& config, const ServerConfig& serverConfig)
{
    const HttpRequest& request = client.getHttpRequest();
    std::string decoded;
    std::string scriptName;
    std::string pathInfo;

    _action = "CGI";
    if (!urlDecode(request.getPath(), decoded) || hasDotDot(decoded)
        || !splitCgiPath(decoded, config.getCgi(), scriptName, pathInfo))
        return (routeErrorHandler(client.getHttpResponse(), 400, request,
                                  std::vector<std::string>(), serverConfig));

    Cgi* cgi = new Cgi(config, buildCgiRequest(request, config, serverConfig, scriptName, pathInfo),
                       client.getId());
    cgi->start();
    if (cgi->isDone())
    {
        int status = cgi->getResult().status;
        delete cgi;
        return (routeErrorHandler(client.getHttpResponse(), status, request,
                                  std::vector<std::string>(), serverConfig));
    }
    client.setCgi(cgi);
}
