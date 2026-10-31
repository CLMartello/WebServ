#include "HttpRequest.hpp"
#include "HttpTypes.hpp"
#include "Parser.hpp"

int main(void)
{
    Parser test;

    test.parse("GET /api/users HTTP/1.9\r\nAAA", 29);

    return (0);
}