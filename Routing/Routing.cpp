//403 access forbidden
//404 not found
//405 method not allowed
//413 content too large ??
//500 internal server error    RouteDecision route(const HttpRequest& request, const ServerConfig& config);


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

void Routing::routeErrorHandler(int errorNumber)
{
    _errorStatusCode = errorNumber;
    _action = "ERROR";
    printRoutingObject();
    //HttpResponse errorResponse;
    //errorResponse.setHttpErrorResponse(_result._errorStatusCode);
}

void Routing::defineAction(const std::string& method)
{
    if (method == "POST")
        _action = "UPLOAD";
    else if (method == "DELETE")
        _action = "DELETE";
    else if (method == "GET")
        _action = "STATIC";
    //Filesystem routeToFilesystem;
    //routeToFilesystem.doSomething(this);
}

void Routing::handleRedirect(const HttpRequest& request, const LocationConfig& config)
{
    (void)*&request;
    (void)*&config;
    //HttpResponse redirectResponse;
    //redirrectResponse.setHttpRedirectResponse(request, this);
}

void Routing::handleCGI(const HttpRequest& request)
{
    (void)*&request;
    //CGI routeToCgi;
    //routeToCgi.doSomething(request, this);
}

bool Routing::defineCGI(std::map<std::string, std::string> cgiConfig)
{
    size_t posExtension = _requestPath.rfind(".");
    std::string extension = _requestPath.substr(posExtension, _requestPath.length());
    
    std::map<std::string, std::string>::const_iterator it;
    it = cgiConfig.find(extension);

    if (it != cgiConfig.end())
    {
        _cgiExtension = extension;
        _cgiInterpreter = it->second;
        return (true);
    }
    return (false);
}

void Routing::reset()
{
    _action.clear();
    _routeRoot.clear();
    _requestPath.clear();
    _cgiExtension.clear();
    _cgiInterpreter.clear();
    _scriptPath.clear();
    _errorStatusCode = 200;

}

void Routing::printRoutingObject()
{
    std::cout << "The error code is: " << _errorStatusCode << std::endl;
    std::cout << std::endl;
    std::cout << "The action is: " << _action << std::endl;
    std::cout << "The route root is: " << _routeRoot << std::endl;
    std::cout << "The request path is: " << _requestPath << std::endl;
    std::cout << std::endl;
    std::cout << "The CGI extension is: " << _cgiExtension << std::endl;
    std::cout << "The CGI interpreter is: " << _cgiInterpreter << std::endl;
    std::cout << "The script path is: " << _scriptPath << std::endl;
    std::cout << std::endl;
    std::cout << "--------------****--------------" << std::endl;
    std::cout << std::endl;
}

void Routing::route(const HttpRequest& request, const std::vector<LocationConfig>& config)
{
    _requestPath = request.getPath();
    size_t posConfig = matchPath(_requestPath, config);
    
    if (posConfig == std::string::npos)
        return (routeErrorHandler(404));
    
    _routeRoot = config[posConfig]._root;

    if (config[posConfig]._redirectCode != 0 &&
        !config[posConfig]._redirectTarget.empty()
    )
    {
       _action = "REDIRECT";
        return (handleRedirect(request, config[posConfig]));
    }

    std::string method = request.getMethod();
    if (!matchMethod(method, config[posConfig]._methods))
        return (routeErrorHandler(405));

    if (_requestPath.rfind(".") != std::string::npos && 
        defineCGI(config[posConfig]._cgi))
    {
        _scriptPath.append(config[posConfig]._root + _requestPath);
        _action = "CGI";
        return (handleCGI(request));
    }   

    defineAction(method);
    printRoutingObject();
}


