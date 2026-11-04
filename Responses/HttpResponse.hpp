#ifndef HTTPRESPONSE_HPP

#define HTTPRESPONSE_HPP

# include "../HTTP/HttpTypes.hpp"
# include "../HTTP/HttpRequest.hpp"

# include <string>
# include <iostream>
# include <vector>
#include <sstream>

class HttpResponse {
private:
    std::string _statusLine;
    std::vector<Header> _headers;
    std::string _body;



    void printHttpResponse();

public:

    HttpResponse();
    ~HttpResponse();

    void setHttpErrorResponse(int errorNumber);
    //void setHttpResponse(HttpRequest request);

};


#endif