#ifndef HTTPTYPES_HPP

#define HTTPTYPES_HPP

# include <string>

static const char* CRLF = "\r\n";

enum parsingStatus {
    INCOMPLETE,
    COMPLETE,
    ERROR
};

struct RequestLine {
    std::string _method;
    std::string _target; 
    std::string _httpVersion;

    RequestLine()
        : _method(), _target(), _httpVersion() {}
};

struct Header {
    std::string name;
    std::string value;
};

struct ParseResult {
    parsingStatus   _parsingStatus;
    int             _errorStatusCode;

    ParseResult()
        : _parsingStatus(INCOMPLETE), _errorStatusCode(0) {}
};

#endif
