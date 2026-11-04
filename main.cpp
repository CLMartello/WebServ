#include "HTTP/HttpRequest.hpp"
#include "HTTP/HttpTypes.hpp"
#include "HTTP/Parser.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

//main to copy_test.sh
// int main()
// {
//     std::ifstream file("request.txt", std::ios::binary);

//     if (!file.is_open())
//     {
//         std::cerr << "Error opening request.txt" << std::endl;
//         return 1;
//     }

//     std::stringstream buffer;
//     buffer << file.rdbuf();

//     std::string request = buffer.str();

//     file.close();

//     //std::cout << "Request size: " << request.size() << " bytes" << std::endl;

//     Parser parser;

//     parser.parse(
//         const_cast<char *>(request.c_str()),
//         request.size()
//     );

//     return 0;
// }


int main(void)
{
    Parser test;

    std::string request = "GET / HTTP/1.9\r\nHost: localhost\r\nX-Custom:\r\n\r\n";
    size_t size = request.length();

    const char* requestChar = request.c_str();

    test.parse(requestChar, size);

    return (0);
}


