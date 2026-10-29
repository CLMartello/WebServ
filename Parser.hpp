#ifndef PARSER_HPP

#define PARSER_HPP

# include "HttpTypes.hpp"
# include <string>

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

    ParserResult parse(const char* bytes, std::size_t size);



private:
    HttpRequest _httpRequest;
    ParseResult _result;
    State _state;

    std::string _incompleteBuffer;

    std::size_t _contentLength;
    std::size_t _bodyBytesReceived;
    std::size_t _currentChunkSize;
    std::size_t _maximumBodySize;

    bool _hasContentLength;
    bool _isChunked;

    void parseRequestLine();
    void parseHeaders();
    void parseFixedBody();
    void parseChunkSize();
    void parseChunkData();
    void parseChunkEnd();
    void parseTrailers();
};

#endif