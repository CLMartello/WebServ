#ifndef HTTPTYPES_HPP

#define HTTPTYPES_HPP

# include <string>

static const char* CRFL = "\r\n";

enum method {
    UNKNOWN,
    GET,
    POST,
    DELETE
};

enum parsingStatus {
    INCOMPLETE,
    COMPLETE,
    ERROR
};

struct RequestLine {
    method      _method;
    std::string _target; 
    std::string _httpVersion;

    RequestLine()
        : _method(UNKNOWN), _target(), _httpVersion() {}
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
