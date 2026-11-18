#include "HttpResponse.hpp"

HttpResponse::HttpResponse()
    :   _httpVersion("HTTP/1.1"),
        _errorStatusCode(200),
        _statusLineMessage("OK")
{
}

HttpResponse::~HttpResponse() {}

void HttpResponse::printHttpResponse()
{
    std::cout << _finalResponse << std::endl;
}

static std::string intToString(int number)
{
    std::ostringstream ss;
    ss << number;
    return (ss.str());
}

void Routing::handleMethodsAllowed()
{

}

void HttpResponse::setHttpErrorResponse(int errorNumber, const HttpRequest& request)
{
    Header header;
    
    if (errorNumber == 400)
        _statusLineMessage = "Bad Request";
    else if (errorNumber == 404)
        _statusLineMessage = "Not Found";
    else if (errorNumber == 405)
    {
        handleMethodsAllowed();
        _statusLineMessage = "Method Not Allowed";
    }
    else if (errorNumber == 413)
        _statusLineMessage = "Content Too Large";
    else if (errorNumber == 501)
        _statusLineMessage = "Not Implemented";
    else if (errorNumber == 505)
        _statusLineMessage = "HTTP Version Not Supported";

    _errorStatusCode = errorNumber;
    _body.append(intToString(_errorStatusCode) + " " + _statusLineMessage);

    header.name = "Content-Type";
    header.value = "text/plain; charset=utf-8";
    _headers.push_back(header);

    header.name = "Content-Length";
    header.value = intToString(_body.length());
    _headers.push_back(header);

    if (request.getCloseConnection())
    {
        header.name = "Connection";
        header.value = "close";
        _headers.push_back(header);
    }

    createFinalResponse();
    printHttpResponse();
}


void HttpResponse::setHttpRedirectResponse(const HttpRequest& request, const LocationConfig& config, const Routing& routing)
{
    (void)*&request;
    (void)*&config;
    (void)*&routing;
}

void HttpRequest::setHeader(std::string name, std::string value)
{
    Header header;

    header.name = name;
    header.value = value;

    _headers.push_back(header);
}

void HttpResponse::setHttpResponse(const HttpRequest& request)
{
    //Header header;

    //header.name = "Content-Length";
    //header.value = intToString(_body.length());
    //_headers.push_back(header);

    setHeader("Content-Length", intToString(_body.length()));

    if (request.getCloseConnection())
    {
        //header.name = "Connection";
        //header.value = "close";
        //_headers.push_back(header);

        setHeader("Connection", "close");
    }

    createFinalResponse();
    printHttpResponse();
}

void HttpResponse::createFinalResponse()
{
    _finalResponse.append(_httpVersion + " " +
                        intToString(_errorStatusCode) + " " + 
                        _statusLineMessage + CRLF);
    for (size_t i = 0; i < _headers.size(); i++)
    {
        _finalResponse.append(_headers[i].name + ": " + _headers[i].value + CRLF);
    }
    _finalResponse.append(CRLF + _body);
}

const std::string HttpResponse::getFinalResponse() const
{
    return (_finalResponse);
}
