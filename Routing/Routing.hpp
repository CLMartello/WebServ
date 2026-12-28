#ifndef ROUTING_HPP

#define ROUTING_HPP

# include "../HTTP/HttpRequest.hpp"
# include "../Responses/HttpResponse.hpp"
# include "../Server_Configuration/includes/LocationConfig.hpp"

# include <string>
# include <vector>
# include <iostream>

class HttpResponse;
class ClientRequest;
class ServerConfig;

class Routing {
public:
    Routing();
    ~Routing();

    void route(ClientRequest &client, const std::vector<LocationConfig>& config, const ServerConfig& serverConfig);

private:
    std::string _action;
    std::string _routeRoot;
    std::string _requestPath;
    int         _errorStatusCode;

    size_t matchPath(const std::string& requestPath, const std::vector<LocationConfig>& location) const;
    void routeErrorHandler(HttpResponse &errorResponse, int errorNumber, const HttpRequest& request, const std::vector<std::string>& locationMethods, const ServerConfig& serverConfig);
    void defineAction(ClientRequest& client, const LocationConfig& config, const ServerConfig& serverConfig);
    void handleRedirect(HttpResponse &redirectResponse, const HttpRequest& request, const LocationConfig& config);
    void handleCGI(ClientRequest& client, const LocationConfig& config, const ServerConfig& serverConfig);
    bool defineCGI(std::map<std::string, std::string> cgiConfig);
    bool cleanRequestPath(ClientRequest& client, const ServerConfig& serverConfig);

    void routingReset();
};

bool splitCgiPath(const std::string& path, const std::map<std::string, std::string>& cgi,
                  std::string& script, std::string& pathInfo);

#endif