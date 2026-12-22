#include "Routing.hpp"
#include "../EventLoop/ClientRequest.hpp"
#include "FileSystem/FileSystem.hpp"
#include "FileSystem/FileSysInterface.hpp"
#include "Cgi/Cgi.hpp"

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
        std::string locationPath = location[i].getPath();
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

void Routing::routeErrorHandler(HttpResponse& errorResponse, int errorNumber,
                       const HttpRequest& request,
                       const std::vector<std::string>& locationMethods,
                       const ServerConfig& serverConfig)
{
    _errorStatusCode = errorNumber;
    _action = "ERROR";
    
    if (errorNumber == 405)
    {
        std::string value;

        for (size_t i = 0; i < locationMethods.size(); i++)
        {
            if (i != 0)
                value.append(", ");
            value.append(locationMethods[i]);               
        }
        errorResponse.setHeader("Allow", value);
    }

    errorResponse.setHttpErrorResponse(errorNumber, request, serverConfig);
}

void Routing::defineAction(ClientRequest& client, const LocationConfig& config, const ServerConfig& serverConfig)
{
    const HttpRequest& request = client.getHttpRequest();
    HttpResponse& fileResponse = client.getHttpResponse();
    const std::string& method = request.getMethod();
    FileResult file;

    if (method == "GET" || method == "DELETE")
        file = handleFileRequest(config, method, request.getPath(), request.getQuery(), "");
    else if (method == "POST")
        file = handleFileRequest(config, method, request.getPath(), request.getQuery(), request.getBody());

    if (file.status >= 400)
        fileResponse.setHttpErrorResponse(file.status, request, serverConfig);
    else if (method == "GET" && file.status == 200)
        fileResponse.setHttpStaticResponse(file.status, file.contentType, file.body, request);
    else if (method == "POST" && file.status == 201)
        fileResponse.setHttpUploadResponse(file.location, request);
    else if (method == "DELETE" && file.status == 204)
        fileResponse.setHttpDeleteResponse(request);
}

void Routing::handleRedirect(HttpResponse& redirectResponse, const HttpRequest& request, const LocationConfig& config)
{
    _action = "REDIRECT";
    redirectResponse.setHttpRedirectResponse(request, config);
}

void Routing::handleCGI( ClientRequest& client, const LocationConfig& config, const ServerConfig& serverConfig)
{
    CgiRequest request;

    // 1. Resolver el path seguro del script con buildPath().
    // 2. Comprobar que el script existe y es ejecutable.
    // 3. Copiar método, URI, query y body.
    // 4. Convertir los headers HTTP a request.headers.
    // 5. Obtener nombre y puerto del servidor.
    // 6. Crear e iniciar Cgi.
    // 7. Asociar el CGI al ClientRequest.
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

void Routing::routingReset()
{
    _action.clear();
    _routeRoot.clear();
    _requestPath.clear();
    _errorStatusCode = 200;
}

void Routing::route(ClientRequest& client, const std::vector<LocationConfig>& config, const ServerConfig& serverConfig)
{
    const HttpRequest& request = client.getHttpRequest(); 

    _requestPath = request.getPath();
    size_t posConfig = matchPath(_requestPath, config);
    
    if (posConfig == std::string::npos)
        return (routeErrorHandler(client.getHttpResponse(), 404, request, std::vector<std::string>(), serverConfig));
    
    _routeRoot = config[posConfig].getRoot();

    if (config[posConfig].getRedirectCode() != 0 &&
        !config[posConfig].getRedirectTarget().empty()
    )
        return (handleRedirect(client.getHttpResponse(), request, config[posConfig]));

    std::string method = request.getMethod();
    if (!matchMethod(method, config[posConfig].getMethods()))
        return (routeErrorHandler(client.getHttpResponse(), 405, request, config[posConfig].getMethods(), serverConfig));

    if (_requestPath.rfind(".") != std::string::npos && 
        defineCGI(config[posConfig].getCgi()))
        return (handleCGI(request, config[posConfig]));

    defineAction(client, config[posConfig], serverConfig);
}


