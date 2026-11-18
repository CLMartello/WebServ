#include "HttpRequest.hpp"
#include <iostream>

HttpRequest::HttpRequest()
    : _closeConnection(false)
{
}

HttpRequest::~HttpRequest() {}

void HttpRequest::setPathAndQuery()
{
    std::string target;

    size_t posAuthority = _request._target.find("://");
    if (posAuthority != std::string::npos)
    {
        size_t posPath = _request._target.find('/', posAuthority + 3);
        if (posPath == std::string::npos)
            target = "/";
        else
            target = _request._target.substr(posPath);
    }
    else
        target = _request._target;

    size_t posQuery = target.find('?');

    if (posQuery == std::string::npos)
    {
        _path = target;
        _query.clear();
    }
    else
    {
        _path = target.substr(0, posQuery);
        _query = target.substr(posQuery + 1);
    }
}

void HttpRequest::setConnection()
{
    for (size_t i = 0; i < _headers.size(); i++)
    {
        if (strCmpCaseInsensitive(_headers[i].name, "connection"))
        {
            if (strCmpCaseInsensitive(_headers[i].value, "close") ||
                _headers[i].value.find("close") != std::string::npos)
                _closeConnection = true;
        }
    }
}

void HttpRequest::setRequest(std::string method, std::string target, std::string version)
{
    _request._method = method;
    _request._target = target;
    _request._httpVersion = version;
    setPathAndQuery();
}

void HttpRequest::setHeader(std::string name, std::string value)
{
    Header header;

    header.name = name;
    header.value = value;

    _headers.push_back(header);
    setConnection();
}

// void HttpRequest::printHttpRequestBody()
// {
//     std::cout << "This is the method: "<< _request._method << std::endl;
//     std::cout << "This is the target: "<< _request._target << std::endl;
//     std::cout << "This is the version: "<< _request._httpVersion << std::endl;
//     if (_headers.size() > 0)
//     {
//         for (size_t i = 0; i < _headers.size(); i++)
//         {
//             std::cout << "This is the header name[" << i << "]: " << _headers[i].name << std::endl;
//             std::cout << "This is the header value[" << i << "]: " << _headers[i].value << std::endl;
//         }
//     }
//     std::cout << "This is the URI: "<< _path << std::endl;
//     std::cout << "This is the query: "<< _query << std::endl;
//     std::cout << "This is the body: "<< _body << std::endl;
//     std::cout << "This is the connection (0 is open and 1 is close): " << _closeConnection << std::endl;
// }

void HttpRequest::setBody(std::string body, size_t size)
{
    _body.append(body, 0, size);
}

const std::string& HttpRequest::getMethod() const
{
    return (_request._method);
}

const std::vector<Header>& HttpRequest::getHeaders() const
{
    return (_headers);
}

const std::string& HttpRequest::getPath() const
{
    return (_path);
}

const std::string& HttpRequest::getQuery() const
{
    return (_query);
}

const std::string& HttpRequest::getBody() const
{
    return (_body);
}

bool HttpRequest::getCloseConnection() const
{
    return (_closeConnection);
}

void HttpRequest::resetHttpRequest()
{
    _request._method.clear();
    _request._target.clear();
    _request._httpVersion.clear();
    _headers.clear();
    _path.clear();
    _query.clear();
    _body.clear();
    _closeConnection = false;
}