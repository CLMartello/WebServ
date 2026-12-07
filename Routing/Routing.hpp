#ifndef ROUTING_HPP

#define ROUTING_HPP

# include "../HTTP/HttpRequest.hpp"
# include "../Responses/HttpResponse.hpp"
# include "../Server_Configuration/includes/LocationConfig.hpp"

# include <string>
# include <vector>
# include <iostream>

class HttpResponse;

class Routing {
public:
    Routing();
    ~Routing();

    void route(const HttpRequest& request, const std::vector<LocationConfig>& config);

private:
    std::string _action;
    std::string _routeRoot;
    std::string _requestPath;
    int         _errorStatusCode;

    size_t matchPath(const std::string& requestPath, const std::vector<LocationConfig>& location) const;
    void routeErrorHandler(int errorNumber, const HttpRequest& request, const std::vector<std::string>& locationMethods);
    void defineAction(const HttpRequest& request, const LocationConfig& config);
    void handleRedirect(const HttpRequest& request, const LocationConfig& config);
    void handleCGI(const HttpRequest& request, const LocationConfig& config);
    bool defineCGI(std::map<std::string, std::string> cgiConfig);

    void routingReset();
    //void printRoutingObject();


};

#endif