#ifndef PARSER_HPP

#define PARSER_HPP

# include "HttpTypes.hpp"
# include "HttpRequest.hpp"

# include <string>
# include <iostream>
# include <cctype>

class Parser {
public:
    enum State {
        REQUEST_LINE,
        HEADERS,
        FIXED_BODY,
        CHUNK_SIZE,
        CHUNK_DATA,
        CHUNK_END,
        TRAILERS,
        FINISHED,
        FAILED
    };

    Parser();
    ~Parser();

    ParseResult parse(const char* bytes, std::size_t size);

private:
    HttpRequest _httpRequest;
    ParseResult _result;
    State _state;

    std::string _incompleteBuffer;

    // size_t _contentLength;
    // size_t _bodyBytesReceived;
    // size_t _currentChunkSize;
    // size_t _maximumBodySize;

    // bool _hasContentLength;
    // bool _isChunked;

    void errorHandler(int errorNumber);

    bool parseRequestLine();
    bool parseHeaders();
    bool parseFixedBody();
    bool parseChunkSize();
    bool parseChunkData();
    bool parseChunkEnd();
    bool parseTrailers();
    
    
};

#endif