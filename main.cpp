#include "HttpRequest.hpp"
#include "HttpTypes.hpp"
#include "Parser.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

//main to copy_test.sh
int main()
{
    std::ifstream file("request.txt", std::ios::binary);

    if (!file.is_open())
    {
        std::cerr << "Error opening request.txt" << std::endl;
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    std::string request = buffer.str();

    file.close();

    //std::cout << "Request size: " << request.size() << " bytes" << std::endl;

    Parser parser;

    parser.parse(
        const_cast<char *>(request.c_str()),
        request.size()
    );

    return 0;
}


// int main(void)
// {
//     Parser test;

//     //std::string request = "POST /api/test HTTP/1.1\r\nHost: example.com\r\nContent-Type: application/json\r\nContent-Length: 8\r\nConnection: close\r\n\r\n{msg:hi}Lalala";
//     //std::string request = "POST /upload HTTP/1.1\r\nHost: example.com\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nHello\r\n6\r\n World\r\n0\r\n\r\n";
//     std::string request = "POST /upload HTTP/1.1\r\nHost: localhost\r\nContent-Type: text/plain\r\nContent-Length: 5\r\nConnection keep-alive\r\n\r\nhel\r\nlo";
//     size_t size = request.length();

//     const char* requestChar = request.c_str();

//     test.parse(requestChar, size);

//     return (0);
// }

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

