#ifndef HTTPRESPONSE_HPP

#define HTTPRESPONSE_HPP

# include "../HTTP/HttpTypes.hpp"
# include "../HTTP/HttpRequest.hpp"
# include "../HTTP/HttpTypes.hpp"
# include "../HTTP/ParserUtils.hpp"
# include "../Server_Configuration/includes/LocationConfig.hpp"
# include "../Routing/Routing.hpp"

# include <string>
# include <iostream>
# include <vector>
#include <sstream>
#define CRLF "\r\n"

class Routing;
class ServerConfig;
struct FileResult;

class HttpResponse {
private:
    std::string         _httpVersion;
    int                 _errorStatusCode;
    std::string         _statusLineMessage;
    std::vector<Header> _headers;
    std::string         _body;
    std::string         _finalResponse;

    void getErrorMessage(int errorNumber);
    void setContentLengthAndConnection(const HttpRequest& request);
    void createFinalResponse();
    void printHttpResponse() const;

public:

    HttpResponse();
    ~HttpResponse();

    void setHttpErrorResponse(int errorNumber, const HttpRequest& request, const ServerConfig& serverConfig);
    void setHttpRedirectResponse(const HttpRequest& request, const LocationConfig& config);
    void setHttpLocationResponse(int code, const std::string& location, const HttpRequest& request);
    void setHttpUploadResponse(std::string location, const HttpRequest& request);
    void setHttpDeleteResponse(const HttpRequest& request);
    void setHttpStaticResponse(int statusCode, std::string contentType, std::string body, const HttpRequest& request);
    void setHttpCgiResponse(const FileResult& result, const HttpRequest& request);

    void setHeader(std::string name, std::string value);
    void setBody(std::string body);

    const std::string getFinalResponse() const;
    void resetHttpResponse();
};


#endif