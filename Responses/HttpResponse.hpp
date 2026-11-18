#ifndef HTTPRESPONSE_HPP

#define HTTPRESPONSE_HPP

# include "../HTTP/HttpTypes.hpp"
# include "../HTTP/HttpRequest.hpp"
# include "../HTTP/HttpTypes.hpp"
# include "../HTTP/ParserUtils.hpp"
# include "../Routing/LocationConfig.hpp"
# include "../Routing/Routing.hpp"

# include <string>
# include <iostream>
# include <vector>
#include <sstream>

class Routing;

class HttpResponse {
private:
    std::string         _httpVersion;
    int                 _errorStatusCode;
    std::string         _statusLineMessage;
    std::vector<Header> _headers;
    std::string         _body;
    std::string         _finalResponse;


    void createFinalResponse();
    void printHttpResponse();

public:

    HttpResponse();
    ~HttpResponse();

    void setHttpErrorResponse(int errorNumber, const HttpRequest& request);
    void setHttpResponse(const HttpRequest& request);
    void setHttpRedirectResponse(const HttpRequest& request, const LocationConfig& config, const Routing& routing);

    void setHeader(std::string name, std::string value);

    const std::string getFinalResponse() const;

};


#endif