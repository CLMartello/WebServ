#include "../HttpResponse.hpp"

// int main(void)
// {
//     HttpRequest test1;

//     // Test 1: Upload location
//     test1.setRequest("GET", "/uploads", "HTTP/1.1");
//     test1.setHeader("Host", "hub.local");
//     test1.setHeader("Content-Length", "4");
//     test1.setBody("test", 4);

//     HttpResponse response;
//     response.setHttpErrorResponse(405, test1);

//     return (0);
// }

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "../../HTTP/HttpRequest.hpp"
#include "../HttpResponse.hpp"

static bool readFile(
    const std::string& path,
    std::string& body)
{
    std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);

    if (!file.is_open())
        return false;

    std::ostringstream content;

    content << file.rdbuf();

    if (file.bad())
        return false;

    body = content.str();
    return true;
}

int main()
{
    const std::string filePath = "www/index.html";
    std::string body;

    HttpRequest request;

    request.setRequest("GET", "/index.html", "HTTP/1.1");
    request.setHeader("Host", "hub.local");

    HttpResponse response;

    if (!readFile(filePath, body))
    {
        response.setHttpErrorResponse(404, request);
    }
    else
    {
        response.setHttpStaticResponse(
            200,
            "text/html",
            body,
            request);
    }

    return 0;
}
