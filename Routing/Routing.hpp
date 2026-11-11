#ifndef ROUTING_HPP

#define ROUTING_HPP

# include "../HTTP/HttpRequest.hpp"
# include "LocationConfig.hpp"

# include <string>
# include <vector>

STATIC
UPLOAD
DELETE
CGI
REDIRECT
AUTOINDEX
ERROR


class Routing {
private:
    std::string _action;
    std::string _routeRoot;
    std::string _requestPath;
    std::string _cgiExtension;
    std::string _cgiInterpreter;
    std::string _scriptPath;
    int         _errorStatusCode;
    size_t         _indexLocation;

    bool matchPath(const std::string& path, const std::vector<LocationConfig>& location) const;
    void defineAction(const std::string& method) const;
    void defineRoute();
    void handleRedirect(const HttpRequest& request)


public:
    Routing();
    ~Routing();

    void route(const HttpRequest& request, const std::vector<LocationConfig>& config);
};


//receive a complete HTTP request
//receive the config object
//filter tehe right config location based on the address/port and host
//check if method is allowed in that location
//apply route rules: redirect, root, index, autoindex, upload or CGI


#endif