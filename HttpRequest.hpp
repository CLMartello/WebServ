#ifndef HTTPREQUEST_HPP

#define HTTPREQUEST_HPP

# include "HttpTypes.hpp"
# include <string>

class HttpRequest {
private:
    RequestLine _request;
    std::vector<Header> _headers;
    std::string path;
    std::string query;
    std::string body;
    std::string connection;
public:
    setRequest;
    setHeader;
    setPath;
    setQuery;
    setBody;
    setConnection;
};

#endif