#include "Routing.hpp"

Routing::Routing()
    : _errorStatusCode(200)
{
}

Routing::~Routing() {}

size_t Routing::matchPath(const std::string& requestPath, const std::vector<LocationConfig>& location) const
{
    size_t bestMatch = std::string::npos;
    size_t bestLength = 0;

    for (size_t i = 0; i < location.size(); i++)
    {
        std::string locationPath = location[i]._path;
        bool matches = false;

        if (locationPath == "/")
            matches = true;
        else if (requestPath == locationPath)
            matches = true;
        else if (requestPath.length() > locationPath.length() &&
                requestPath.compare(0, locationPath.length(), locationPath) == 0 &&
                requestPath[locationPath.length()] == '/')
            matches = true;

        if (matches && (bestLength < locationPath.length()))
        {
            bestMatch = i;
            bestLength = locationPath.length();
        }
    }
    return (bestMatch);
}

static bool matchMethod(const std::string& requestMethod, const std::vector<std::string>& locationMethods)
{
    for (size_t i = 0; i < locationMethods.size(); i++)
    {
        if (requestMethod == locationMethods[i])
            return (true);
    }
    return (false);
}

static void build405rResponse(const std::vector<std::string>& locationMethods, HttpResponse& errorResponse)
{
    std::string value;

    for (size_t i = 0; i < locationMethods.size(); i++)
    {
        header.name.append(locationMethods[i]);
        if (i < locationMethods -1)
            header.name.append(", ");
    }
    errorResponse.setHeader("Allow", value);
}

void Routing::routeErrorHandler(int errorNumber, const HttpRequest& request, const std::vector<std::string>& locationMethods)
{
    HttpResponse errorResponse;

    _errorStatusCode = errorNumber;
    _action = "ERROR";
    
    if (errorNumber == 405)
    {
        std::string value;

        for (size_t i = 0; i < locationMethods.size(); i++)
        {
            value.append(locationMethods[i]);
            if (i < (locationMethods -1))
               value.append(", ");
        }
        errorResponse.setHeader("Allow", value);
    }

    errorResponse.setHttpErrorResponse(errorNumber, request);
}

void Routing::defineAction(const HttpRequest& request, const LocationConfig& config)
{
    (void)*&config;
    std::string method = request.getMethod();

    if (method == "POST")
        _action = "UPLOAD";
    else if (method == "DELETE")
        _action = "DELETE";
    else if (method == "GET")
        _action = "STATIC";

    //Filesystem routeToFilesystem;
    //routeToFilesystem.doSomething(request, locatioConfig, this);
}

void Routing::handleRedirect(const HttpRequest& request, const LocationConfig& config)
{
    (void)*&request;
    (void)*&config;
    _action = "REDIRECT";
    printRoutingObject();
    //HttpResponse redirectResponse;
    //redirrectResponse.setHttpRedirectResponse(request, locationConfig, this);
}

void Routing::handleCGI(const HttpRequest& request, const LocationConfig& config)
{
    (void)*&request;
    (void)*&config;
    _action = "CGI";
    printRoutingObject();
    //CGI routeToCgi;
    //routeToCgi.doSomething(request, locationConfig, this);
}

bool Routing::defineCGI(std::map<std::string, std::string> cgiConfig)
{
    size_t posExtension = _requestPath.rfind(".");
    std::string extension = _requestPath.substr(posExtension, _requestPath.length());
    
    std::map<std::string, std::string>::const_iterator it;
    it = cgiConfig.find(extension);

    if (it != cgiConfig.end())
        return (true);
    return (false);
}

void Routing::reset()
{
    _action.clear();
    _routeRoot.clear();
    _requestPath.clear();
    _errorStatusCode = 200;
}

// void Routing::printRoutingObject()
// {
//     std::cout << "The error code is: " << _errorStatusCode << std::endl;
//     std::cout << std::endl;
//     std::cout << "The action is: " << _action << std::endl;
//     std::cout << "The route root is: " << _routeRoot << std::endl;
//     std::cout << "The request path is: " << _requestPath << std::endl;
//     std::cout << std::endl;
//     std::cout << "--------------****--------------" << std::endl;
//     std::cout << std::endl;
// }

void Routing::route(const HttpRequest& request, const std::vector<LocationConfig>& config)
{
    _requestPath = request.getPath();
    size_t posConfig = matchPath(_requestPath, config);
    
    if (posConfig == std::string::npos)
        return (routeErrorHandler(404, request, void));
    
    _routeRoot = config[posConfig]._root;

    if (config[posConfig]._redirectCode != 0 &&
        !config[posConfig]._redirectTarget.empty()
    )
        return (handleRedirect(request, config[posConfig]));

    std::string method = request.getMethod();
    if (!matchMethod(method, config[posConfig]._methods))
        return (routeErrorHandler(405, request, config[posConfig]._methods));

    if (_requestPath.rfind(".") != std::string::npos && 
        defineCGI(config[posConfig]._cgi))
        return (handleCGI(request, config[posConfig]));

    defineAction(request, config[posConfig]);
    printRoutingObject();
}


