#ifndef ROUTING_HPP

#define ROUTING_HPP

# include "../HTTP/HttpRequest.hpp"
# include "LocationConfig.hpp"

# include <string>
# include <vector>
# include <iostream>

class Routing {
private:
    std::string _action;
    std::string _routeRoot;
    std::string _requestPath;
    std::string _cgiExtension;
    std::string _cgiInterpreter;
    std::string _scriptPath;
    int         _errorStatusCode;

    size_t matchPath(const std::string& requestPath, const std::vector<LocationConfig>& location) const;
    void routeErrorHandler(int errorNumber);
    void defineAction(const std::string& method);
    void handleRedirect(const HttpRequest& request, const LocationConfig& config);
    void handleCGI(const HttpRequest& request);
    bool defineCGI(std::map<std::string, std::string> cgiConfig);

    void printRoutingObject();

public:
    Routing();
    ~Routing();

    void reset();
    void route(const HttpRequest& request, const std::vector<LocationConfig>& config);
};


//receive a complete HTTP request
//receive the config object
//filter tehe right config location based on the address/port and host
//check if method is allowed in that location
//apply route rules: redirect, root, index, autoindex, upload or CGI


#endif