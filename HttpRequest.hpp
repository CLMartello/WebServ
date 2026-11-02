#ifndef HTTPREQUEST_HPP

#define HTTPREQUEST_HPP

# include "HttpTypes.hpp"
# include <string>
# include <vector>

class HttpRequest {
private:
    RequestLine _request;
    std::vector<Header> _headers;
    std::string _path;
    std::string _query;
    std::string _body;
    std::string _connection;

public:
    void setRequest(std::string method, std::string target, std::string version);
    void setHeader(std::string name, std::string value);
    void setPathAndQuery();
    void setBody(std::string body);
    void setConnection();
};

#endif