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
    std::string prePath;

    size_t posAuthority = _request._target.find("://");
    if (posAuthority != std::string::npos)
    {
        size_t posPath = _request._target.find('/', posAuthority + 3);
        if (posPath == std::string::npos)
            prePath = "/";
        else
            prePath = _request._target.substr(posPath);
    }
    else
        prePath = _request._target;

    size_t posQuery = prePath.find('?');

    if (posQuery == std::string::npos)
    {
        _path = prePath;
        _query.clear();
    }
    else
    {
        _path = prePath.substr(0, posQuery);
        _query = prePath.substr(posQuery + 1);
    }

    std::cout << "This is the Path: " << _path << std::endl;
    std::cout << "This is the Query: " << _query << std::endl;
}

void HttpRequest::setConnection()
{
    for (size_t i = 0; i < _headers.size(); i++)
    {
        if (strCmpCaseInsensitive(_headers[i].name, "connection"))
        {
            if (strCmpCaseInsensitive(_headers[i].value, "close"))
                _closeConnection = true;
            std::cout << "The connection is 0 for open and 1 for close: " << _closeConnection << std::endl;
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
    std::cout << "This is the final Http Request body: "<< _body << std::endl;
}

void HttpRequest::setBody(std::string body, size_t size)
{
    _body.append(body, 0, size);
    //std::cout << "The body append is: " << _body << std::endl;
}
