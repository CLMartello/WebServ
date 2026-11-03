#ifndef HTTPREQUEST_HPP

#define HTTPREQUEST_HPP

# include "HttpTypes.hpp"
# include "HttpUtils.hpp"

# include <string>
# include <vector>
# include <algorithm>

class HttpRequest {
private:
    RequestLine _request;
    std::vector<Header> _headers;
    std::string _path;
    std::string _query;
    std::string _body;
    bool _closeConnection;

public:
    HttpRequest();
    ~HttpRequest();

    void setRequest(std::string method, std::string target, std::string version);
    void setHeader(std::string name, std::string value);
    void setPathAndQuery();
    void setBody(std::string body, size_t size);
    void setConnection();
    void printHttpRequestBody();
};

#endif