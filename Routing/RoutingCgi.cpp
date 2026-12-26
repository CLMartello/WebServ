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
                                  const ServerConfig& serverConfig, const std::string& scriptName)
{
    CgiRequest cgiRequest;
    const std::vector<Header>& headers = request.getHeaders();

    for (size_t i = 0; i < headers.size(); i++)
        cgiRequest.headers[headers[i].name] = headers[i].value;
    cgiRequest.method = request.getMethod();
    cgiRequest.scriptName = scriptName;
    cgiRequest.scriptPath = config.getRoot() + scriptName;
    cgiRequest.query = request.getQuery();
    cgiRequest.body = request.getBody();
    cgiRequest.remoteAddr = "";
    cgiRequest.serverName = serverConfig.getName();
    cgiRequest.serverPort = getServerPort(serverConfig);
    return (cgiRequest);
}

// Starts the CGI and attaches it to the client. The EventLoop then
// polls its pipes and builds the response when it finishes.
void Routing::handleCGI(ClientRequest& client, const LocationConfig& config, const ServerConfig& serverConfig)
{
    const HttpRequest& request = client.getHttpRequest();
    std::string scriptName;

    _action = "CGI";
    if (!urlDecode(request.getPath(), scriptName) || hasDotDot(scriptName))
        return (routeErrorHandler(client.getHttpResponse(), 400, request,
                                  std::vector<std::string>(), serverConfig));

    Cgi* cgi = new Cgi(config, buildCgiRequest(request, config, serverConfig, scriptName), client.getId());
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
