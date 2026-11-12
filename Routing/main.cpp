#include "Routing.hpp"
#include "../HTTP/HttpRequest.hpp"
#include "LocationConfig.hpp"

int main(void)
{
    HttpRequest test6, test7, test8, test9, test10;

    // TEST 6: Simple POST upload
    test6.setRequest("POST", "/uploads", "HTTP/1.1");
    test6.setHeader("Host", "hub.local");
    test6.setHeader("Content-Type", "text/plain");
    test6.setHeader("Content-Length", "5");
    test6.setBody("hello", 5);

    // TEST 7: POST with a larger body
    test7.setRequest("POST", "/uploads", "HTTP/1.1");
    test7.setHeader("Host", "hub.local");
    test7.setHeader("Content-Type", "text/plain");
    test7.setHeader("Content-Length", "11");
    test7.setBody("hello world", 11);

    // TEST 8: POST with an empty body
    test8.setRequest("POST", "/uploads", "HTTP/1.1");
    test8.setHeader("Host", "hub.local");
    test8.setHeader("Content-Length", "0");

    // TEST 9: POST with JSON content
    test9.setRequest("POST", "/uploads", "HTTP/1.1");
    test9.setHeader("Host", "hub.local");
    test9.setHeader("Content-Type", "application/json");
    test9.setHeader("Content-Length", "13");
    test9.setBody("{\"a\": \"123\"}", 12);

    // TEST 10: POST without Content-Length
    test10.setRequest("POST", "/uploads", "HTTP/1.1");
    test10.setHeader("Host", "hub.local");
    test10.setHeader("Content-Type", "text/plain");
    test10.setBody("hello", 5);



    std::vector<LocationConfig> configs;

    LocationConfig configRoot;

    configRoot._path = "/";
    configRoot._root = "www";
    configRoot._methods.push_back("GET");
    configRoot._index.push_back("index.html");
    configRoot._autoIndex = false;
    configRoot._redirectCode = 0;
    configRoot._redirectTarget = "";

    configs.push_back(configRoot);

    LocationConfig configUpload;

    configUpload._path = "/uploads";
    configUpload._root = "www";
    configUpload._methods.push_back("POST");
    configUpload._methods.push_back("DELETE");
    configUpload._index.push_back("index.html");
    configUpload._autoIndex = false;
    configUpload._uploadDir = "www/uploads";
    configUpload._redirectCode = 0;
    configUpload._redirectTarget = "";
    //configUpload._redirectCode = 
    //configUpload._redirectTarget = 
    //configUpload._cgi = ;

    configs.push_back(configUpload);

    LocationConfig configCgi;

    configCgi._path = "/cgi-bin";
    configCgi._root = "www";
    configCgi._methods.push_back("GET");
    configCgi._methods.push_back("POST");
    configCgi._autoIndex = false;
    configCgi._redirectCode = 0;
    configCgi._cgi.insert(std::make_pair(".py", "/usr/bin/python3"));

    configs.push_back(configCgi);

    LocationConfig configRedirect;

    configRedirect._path = "/old-page";
    configRedirect._root = "www";
    configRedirect._autoIndex = false;
    configRedirect._redirectCode = 301;
    configRedirect._redirectTarget = "/new-page";

    configs.push_back(configRedirect);

    Routing router;
    router.route(test6, configs);
    router.reset();
    router.route(test7, configs);
    router.reset();
    router.route(test8, configs);
    router.reset();
    router.route(test9, configs);
    router.reset();
    router.route(test10, configs);

    return (0);
}