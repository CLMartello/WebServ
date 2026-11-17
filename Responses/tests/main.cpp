#include "../HttpResponse.hpp"

int main(void)
{
    HttpRequest test1;

    // Test 1: Upload location
    test1.setRequest("POST", "/uploads", "HTTP/1.1");
    test1.setHeader("Host", "hub.local");
    test1.setHeader("Content-Length", "4");
    test1.setBody("test", 4);

    HttpResponse response;
    response.setHttpErrorResponse(404, test1);

    return (0);
}
