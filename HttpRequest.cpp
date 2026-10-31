//CRFL = carriage rturn line feed, \r\n

#include "HttpRequest.hpp"
#include <iostream>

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
}