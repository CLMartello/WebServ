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

void HttpResponse::setHttpErrorResponse(int errorNumber, const HttpRequest& request)
{
    if (errorNumber == 400)
        _statusLineMessage = "Bad Request";
    else if (errorNumber == 404)
        _statusLineMessage = "Not Found";
    else if (errorNumber == 405)
        _statusLineMessage = "Method Not Allowed";
    else if (errorNumber == 413)
        _statusLineMessage = "Content Too Large";
    else if (errorNumber == 501)
        _statusLineMessage = "Not Implemented";
    else if (errorNumber == 505)
        _statusLineMessage = "HTTP Version Not Supported";

    _errorStatusCode = errorNumber;
    _body.append(intToString(_errorStatusCode) + " " + _statusLineMessage);

    setHeader("Content-Type", "text/plain; charset=utf-8");
    setHeader("Content-Length", intToString(_body.length()));

    if (request.getCloseConnection())
        setHeader("Connection", "close");

    createFinalResponse();
}

void HttpResponse::setHttpRedirectResponse(const HttpRequest& request, const LocationConfig& config)
{
    _errorStatusCode = config._redirectCode;
    setHeader("Location", config._redirectTarget);
    setHeader("Content-Length", "0");

    if (request.getCloseConnection())
        setHeader("Connection", "close");

    createFinalResponse();
}

// void HttpResponse::setHttpUploadResponse(const HttpRequest& request)
// {
//     _errorStatusCode = 201;
//     _statusLineMessage = "Created";
//     //Content-Type: text/plain
//     //Content-Length: 17
//     //Location: /uploads/file.txt
//     setHeader("Content-Length", intToString(_body.length()));

//     if (request.getCloseConnection())
//         setHeader("Connection", "close");

//     createFinalResponse();
// }

void HttpResponse::setHttpStaticResponse(int statusCode, std::string contentType, std::string body, const HttpRequest& request)
{
    _errorStatusCode = statusCode;
    if (_errorStatusCode == 204)
        _statusLineMessage = "No Content";
    // else if (_errorStatusCode == 201)
    //     _statusLineMessage = "Created";
    else
    {
        setHeader("Content-Type", contentType);
        setBody(body);
        setHeader("Content-Length", intToString(_body.length()));
    }

    if (request.getCloseConnection())
        setHeader("Connection", "close");

    createFinalResponse();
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
    printHttpResponse();
}

const std::string HttpResponse::getFinalResponse() const
{
    return (_finalResponse);
}
