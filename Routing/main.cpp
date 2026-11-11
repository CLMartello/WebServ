#include "Routing.hpp"
#include "../HTTP/HttpRequest.hpp"
#include "LocationConfig.hpp"

int main(void)
{
    HttpRequest test1;

    test1.setRequest("POST", "/uploads", "HTTP/1.1");
    test1.setHeader("Host", "localhost");
    test1.setHeader("Content-Type", "text/plain");
    test1.setHeader("Content-Length", "5");
    test1.setHeader("Connection", "keep-alive");
    test1.setBody("hello", 5);

    std::vector<LocationConfig> configs;

    LocationConfig configRoot;

    configRoot._path = "/";
    configRoot._root = "www";
    configRoot._methods.push_back("GET");
    configRoot._index.push_back("index.html");
    configRoot._autoIndex = false;

    configs.push_back(configRoot);

    LocationConfig configUpload;

    configUpload._path = "/uploads";
    configUpload._root = "www";
    configUpload._methods.push_back("POST");
    configUpload._methods.push_back("DELETE");
    configUpload._index.push_back("index.html");
    configUpload._autoIndex = false;
    configUpload._uploadDir = "www/uploads";
    //configUpload._redirectCode = 
    //configUpload._redirectTarget = 
    //configUpload._cgi = ;

    configs.push_back(configUpload);

    Routing router;
    router.route(test1, configs);

    return (0);
}