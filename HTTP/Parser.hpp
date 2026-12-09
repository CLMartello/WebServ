#ifndef PARSER_HPP

#define PARSER_HPP

# include "HttpTypes.hpp"
# include "HttpRequest.hpp"
# include "ParserUtils.hpp"
# include "../Responses/HttpResponse.hpp"
# include "../Routing/Routing.hpp"
# include "../Server_Configuration/includes/LocationConfig.hpp"

# include <string>
# include <iostream>
# include <cctype>
# include <climits>
# include <cerrno>
# include <set>

#define CRLF "\r\n"

class ClientRequest;

class Parser {
public:
    enum State {
        REQUEST_LINE,
        HEADERS,
        FIXED_BODY,
        CHUNK_SIZE,
        CHUNK_BODY,
        TRAILERS,
        FINISHED,
        FAILED
    };

    Parser();
    ~Parser();

    ParseResult parse(ClientRequest &client, const char* bytes, std::size_t size);
    ParseResult parse(ClientRequest &client, const char* bytes, std::size_t size,
                      const std::vector<LocationConfig>& locations);

private:
    HttpRequest _httpRequest;
    ParseResult _result;
    State       _state;

    std::string _incompleteBuffer;

    size_t _contentLength;
    size_t _bodyBytesReceived;
    size_t _currentChunkSize;
    size_t _maximumBodySize;
    
    bool _hasHost;
    bool _hasContentLength;
    bool _isChunked;

    void errorHandler(int errorNumber);
    bool isValidHeaderNameAndValue(const std::string& name, std::string& value);
    bool extractLine(std::string& line);

    bool parseRequestLine();
    bool parseHeaders();
    bool parseFixedBody();
    bool parseChunkBody();
    bool parseChunkSize();
    bool parseTrailers();

    const HttpRequest getHttpRequest() const;
    void resetParser();

};

#endif