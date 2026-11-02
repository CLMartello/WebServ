#include "HttpRequest.hpp"
#include "HttpTypes.hpp"
#include "Parser.hpp"

int main(void)
{
    Parser test;

    //test.parse("GET /api/users HTTP/1.1\r\n", 25);
    test.parse("GET http://example.com/api/users?id=42 HTTP/1.1\r\nHost: example.com\r\nUser-Agent: Mozilla/5.0\r\nAccept: text/html\r\nContent-Type: application/json\r\nContent-Length: 20000\r\nConnection: keep-alive\r\n\r\n", 206);

    return (0);
}

//main to test.sh
// int main(void)
// {
//     Parser test;
//     std::string request;

//     request.assign(
//         std::istreambuf_iterator<char>(std::cin),
//         std::istreambuf_iterator<char>()
//     );

//     test.parse(request.c_str(), request.size());

//     return 0;
// }