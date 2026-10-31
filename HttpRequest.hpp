#ifndef HTTPREQUEST_HPP

#define HTTPREQUEST_HPP

# include "HttpTypes.hpp"
# include <string>
# include <vector>

class HttpRequest {
private:
    RequestLine _request;
    std::vector<Header> _headers;
    std::string path;
    std::string query;
    std::string body;
    std::string connection;
public:
    void setRequest(std::string method, std::string target, std::string version);
    void setHeader();
    void setPath();
    void setQuery();
    void setBody();
    void setConnection();
};

#endif