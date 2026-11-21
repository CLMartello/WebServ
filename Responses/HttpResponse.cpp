#include "HttpResponse.hpp"


    std::string statusLine;
    std::vector<Header> _headers;
    std::string _body;


HttpResponse::HttpResponse()
    : _statusLine("HTTP/1.1 ")
{
}

HttpResponse::~HttpResponse() {}

void HttpResponse::printHttpResponse()
{
    std::cout << std::endl;
    std::cout << "HTTP Response" << std::endl;
    std::cout << _statusLine << std::endl;
    if (_headers.size() > 1)
    {
        for (size_t i = 0; i < _headers.size(); i++)
            std::cout << _headers[i].name << ": " << _headers[i].value << std::endl;
    }
    std::cout << std::endl;
    std::cout << _body << std::endl;
}

static std::string toString(size_t value)
{
    std::ostringstream oss;
    oss << value;
    return oss.str();
}


void HttpResponse::setHttpErrorResponse(int errorNumber)
{
    Header header;

    switch(errorNumber)
    {
        case 501:
        {
            _body.append("Not Implemented");
            break;
        }
        case 505:
        {
            _body.append("HTTP Version Not Supported");
            break;
        }
        case 413:
        {
            _body.append("Content Too Large");
            break;
        }
        default:
        {
            _body.append("Bad Request");
        }
    }
    
    _statusLine.append(toString(errorNumber) + " " + _body);

    header.name = "Content-Type";
    header.value = "text/plain; charset=utf-8";
    _headers.push_back(header);

    header.name = "Content-Length";
    header.value = toString(_body.size());
    _headers.push_back(header);

    printHttpResponse();
}

// void HttpResponse::setHttpResponse(HttpRequest request)
// {

    
// }