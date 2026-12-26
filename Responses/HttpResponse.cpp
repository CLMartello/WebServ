#include "HttpResponse.hpp"
#include "../Server_Configuration/includes/ServerConfig.hpp"
#include "../FileSystem/FileSystem.hpp"

HttpResponse::HttpResponse()
    :   _httpVersion("HTTP/1.1"),
        _errorStatusCode(200),
        _statusLineMessage("OK")
{
}

HttpResponse::~HttpResponse() {}

void HttpResponse::printHttpResponse() const
{
    std::cout << _finalResponse << std::endl;
}

static std::string intToString(int number)
{
    std::ostringstream ss;
    ss << number;
    return (ss.str());
}

void HttpResponse::setHeader(std::string name, std::string value)
{
    Header header;

    header.name = name;
    header.value = value;

    _headers.push_back(header);
}

void HttpResponse::setBody(std::string body)
{
    _body.append(body);
}

void HttpResponse::setContentLengthAndConnection(const HttpRequest& request)
{
    setHeader("Content-Length", intToString(_body.size()));

    if (request.getCloseConnection())
        setHeader("Connection", "close");

    createFinalResponse();
}

void HttpResponse::getErrorMessage(int errorNumber)
{
    if (errorNumber == 400)
        _statusLineMessage = "Bad Request";
    else if (errorNumber == 403)
        _statusLineMessage = "Forbidden";
    else if (errorNumber == 404)
        _statusLineMessage = "Not Found";
    else if (errorNumber == 405)
        _statusLineMessage = "Method Not Allowed";
    else if (errorNumber == 408)
        _statusLineMessage = "Request Timeout";
    else if (errorNumber == 409)
        _statusLineMessage = "Conflict";
    else if (errorNumber == 413)
        _statusLineMessage = "Content Too Large";
    else if (errorNumber == 500)
        _statusLineMessage = "Internal Server Error";
    else if (errorNumber == 501)
        _statusLineMessage = "Not Implemented";
    else if (errorNumber == 502)
        _statusLineMessage = "Bad Gateway";
    else if (errorNumber == 504)
        _statusLineMessage = "Gateway Timeout";
    else if (errorNumber == 505)
        _statusLineMessage = "HTTP Version Not Supported";
}


void HttpResponse::setHttpErrorResponse(int errorNumber, const HttpRequest& request, const ServerConfig& serverConfig)
{
    _errorStatusCode = errorNumber;
    getErrorMessage(errorNumber);

    const std::map<int, std::string>& pages = serverConfig.getErrorPages();
    std::map<int, std::string>::const_iterator page = pages.find(errorNumber);
    bool loaded = false;

    if (page != pages.end() && !page->second.empty())
    {
        std::string path = serverConfig.getRoot();

        if (!path.empty() && path[path.size() - 1] != '/' &&
            page->second[0] != '/')
            path += '/';

        path += page->second;
        loaded = readFileBinary(path, _body);
    }

    if (loaded)
        setHeader("Content-Type", "text/html");
    else
    {
        _body = intToString(errorNumber) + " " + _statusLineMessage;
        setHeader("Content-Type", "text/plain; charset=utf-8");
    }

    setContentLengthAndConnection(request);
}

void HttpResponse::setHttpRedirectResponse(const HttpRequest& request, const LocationConfig& config)
{
    _errorStatusCode = config.getRedirectCode();

    if (_errorStatusCode == 301)
        _statusLineMessage = "Moved Permanently";
    
    setHeader("Location", config.getRedirectTarget());
    setHeader("Content-Length", "0");

    if (request.getCloseConnection())
        setHeader("Connection", "close");

    createFinalResponse();
}

void HttpResponse::setHttpUploadResponse(std::string location, const HttpRequest& request)
{
    _errorStatusCode = 201;
    _statusLineMessage = "Created";

    setHeader("Location", location);
    setHeader("Content-Type", "text/plain");
    setBody("File uploaded");
    setContentLengthAndConnection(request);
}

void HttpResponse::setHttpDeleteResponse(const HttpRequest& request)
{
    _errorStatusCode = 204;
    _statusLineMessage = "No Content";

    if (request.getCloseConnection())
        setHeader("Connection", "close");

    createFinalResponse();
}

void HttpResponse::setHttpStaticResponse(int statusCode, std::string contentType, std::string body, const HttpRequest& request)
{
    _errorStatusCode = statusCode;
    setHeader("Content-Type", contentType);
    setBody(body);
    setContentLengthAndConnection(request);
}

void HttpResponse::createFinalResponse()
{
    _finalResponse.clear();
    _finalResponse.append(_httpVersion + " " +
                        intToString(_errorStatusCode) + " " + 
                        _statusLineMessage + CRLF);
    for (size_t i = 0; i < _headers.size(); i++)
    {
        _finalResponse.append(_headers[i].name + ": " + _headers[i].value + CRLF);
    }
    _finalResponse.append(CRLF + _body);
}

void HttpResponse::resetHttpResponse()
{
    _httpVersion = "HTTP/1.1";
    _errorStatusCode = 200;
    _statusLineMessage = "OK";
    _headers.clear();
    _body.clear();
    _finalResponse.clear();    
}

const std::string HttpResponse::getFinalResponse() const
{
    printHttpResponse();
    return (_finalResponse);
}
