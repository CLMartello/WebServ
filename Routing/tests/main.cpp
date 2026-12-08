#include "../Routing.hpp"
#include "../../HTTP/HttpRequest.hpp"
#include "../../LocationConfig.hpp"

int main(void)
{
    HttpRequest test20, test21, test22, test23, test24, test25;
    
    // Test 20: Root location
    test20.setRequest("GET", "/", "HTTP/1.1");
    test20.setHeader("Host", "hub.local");

    // Test 21: Upload location
    test21.setRequest("POST", "/uploads", "HTTP/1.1");
    test21.setHeader("Host", "hub.local");
    test21.setHeader("Content-Length", "4");
    test21.setBody("test", 4);

    // Test 22: Upload subpath
    test22.setRequest("POST", "/uploads/file.txt", "HTTP/1.1");
    test22.setHeader("Host", "hub.local");
    test22.setHeader("Content-Length", "4");
    test22.setBody("test", 4);

    // Test 23: CGI location
    test23.setRequest("GET", "/cgi-bin/test.py", "HTTP/1.1");
    test23.setHeader("Host", "hub.local");

    // Test 24: CGI subpath
    test24.setRequest("GET", "/cgi-bin/folder/test.py", "HTTP/1.1");
    test24.setHeader("Host", "hub.local");

    // Test 25: Redirect location
    test25.setRequest("GET", "/old-page", "HTTP/1.1");
    test25.setHeader("Host", "hub.local");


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
    router.route(test20, configs);
    router.reset();
    router.route(test21, configs);
    router.reset();
    router.route(test22, configs);
    router.reset();
    router.route(test23, configs);
    router.reset();
    router.route(test24, configs);
    router.reset();
    router.route(test25, configs);
    router.reset();

    return (0);
}
