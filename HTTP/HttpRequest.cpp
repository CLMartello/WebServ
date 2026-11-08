//CRFL = carriage rturn line feed, \r\n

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
        _uri = target;
        _query.clear();
    }
    else
    {
        _uri = target.substr(0, posQuery);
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
    if (method == "GET")
        _request._method = GET;
    else if (method == "POST")
        _request._method = POST;
    else if (method == "DELETE")
        _request._method = DELETE;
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

void HttpRequest::printHttpRequestBody()
{
    std::cout << "This is the method: "<< _request._method << std::endl;
    std::cout << "This is the target: "<< _request._target << std::endl;
    std::cout << "This is the version: "<< _request._httpVersion << std::endl;
    if (_headers.size() > 0)
    {
        for (size_t i = 0; i < _headers.size(); i++)
        {
            std::cout << "This is the header name[" << i << "]: " << _headers[i].name << std::endl;
            std::cout << "This is the header value[" << i << "]: " << _headers[i].value << std::endl;
        }
    }
    std::cout << "This is the URI: "<< _uri << std::endl;
    std::cout << "This is the query: "<< _query << std::endl;
    std::cout << "This is the body: "<< _body << std::endl;
    std::cout << "This is the connection (0 is open and 1 is close): " << _closeConnection << std::endl;
}

void HttpRequest::setBody(std::string body, size_t size)
{
    _body.append(body, 0, size);
}
