#include "Parser.hpp"

Parser::Parser()
    :   _state(REQUEST_LINE),
        _contentLength(0),
        _bodyBytesReceived(0),
        _currentChunkSize(0),
        _maximumBodySize(0),
        _hasContentLength(false),
        _isChunked(false)   
{    
}

Parser::~Parser() {}

ParseResult Parser::parse(const char* bytes, std::size_t size)
{
    bool continueParse = true;
    _result._parsingStatus = INCOMPLETE;
    _result._errorStatusCode = 0;

    incompleteBuffer.append(bytes, size);
    while (continueParse)
    {
        if (_state == REQUEST_LINE)
            continueParse = parseRequestLine();
        else if (_state == HEADERS)
            continueParse = parseHeaders();
        else if (_state == FIXED_BODY)
            continueParse = parseFixedBody();
        else if (_state == CHUNK_SIZE)
            continueParse = parseChunkSize();
        else if (_state == CHUNK_DATA)
            continueParse = parseChunkData();
        else if (_state == CHUNK_END)
            continueParse = parseChunkEnd();
        else if (_state == TRAILERS)
            continueParse = parseTrailers();
        else if (_state == FINISHED)
        {
            _result._parsingStatus = COMPLETE;
            break;
        }
        else if (_state == FAILED)
        {
            _result._parsingStatus = ERROR;
            break;
        }
    }
    return (_result);
}

void Parser::parseRequestLine() {
    std::sstream ss >> incompleteBuffer;

}

void Parser::parseHeaders() {}

void Parser::parseFixedBody() {}

void Parser::parseChunkSize() {}

void Parser::parseChunkData() {}

void Parser::parseChunkEnd() {}

void Parser::parseTrailers() {}