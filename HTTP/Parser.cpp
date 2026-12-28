#include "HTTP/Parser.hpp"
#include "EventLoop/ClientRequest.hpp"

Parser::Parser()
    :   _state(REQUEST_LINE),
        _contentLength(0),
        _bodyBytesReceived(0),
        _currentChunkSize(0),
        _maximumBodySize(1024 * 1024),
        _hasHost(false),
        _hasContentLength(false),
        _isChunked(false)   
{    
}

Parser::~Parser() {}

ParseResult Parser::parse(ClientRequest &client, const char* bytes, std::size_t size,
                          const ServerConfig& serverConfig)
{
    bool continueParse = true;
    _result._parsingStatus = INCOMPLETE;
    _result._errorStatusCode = 0;

    _incompleteBuffer.append(bytes, size);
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
        else if (_state == CHUNK_BODY)
            continueParse = parseChunkBody();
        else if (_state == TRAILERS)
            continueParse = parseTrailers();
        else if (_state == FINISHED || _state == FAILED)
            break;
    }
    if (_state == FINISHED)
    {
        _result._parsingStatus = COMPLETE;
        client.getHttpRequest() = getHttpRequest();
        const ServerConfig& server = client.selectServer(serverConfig);
        client.getRouting().route(client, server.getLocations(), server);
        //resetParser();
    }
    if (_state == FAILED)
    {
        _result._parsingStatus = ERROR;
        client.getHttpRequest() = getHttpRequest();
        client.getHttpResponse().setHttpErrorResponse(_result._errorStatusCode, client.getHttpRequest(), serverConfig);
        //resetParser();
    }

    return (_result);
}

void Parser::errorHandler(int errorNumber)
{
    _result._parsingStatus = ERROR;
    _result._errorStatusCode = errorNumber;
    _state = FAILED;
}

bool Parser::extractLine(std::string& line)
{
    size_t posCRLF = _incompleteBuffer.find(CRLF);

    if (posCRLF == std::string::npos)
        return (false);

    line = _incompleteBuffer.substr(0, posCRLF);
    _incompleteBuffer.erase(0, posCRLF + 2);
    
    return (true);
}

bool Parser::parseRequestLine()
{
    std::string requestLine;
    if (!extractLine(requestLine))
        return (false);
    
    size_t firstSpace = requestLine.find(' ');
    size_t secondSpace = requestLine.find(' ', firstSpace + 1);

    if (firstSpace == std::string::npos || secondSpace == std::string::npos)
        return (errorHandler(400), false);

    std::string method = requestLine.substr(0, firstSpace);
    if (!isValidChars(method))
        return (errorHandler(400), false);
    if (method != "GET" && method != "POST" && method != "DELETE")
        return (errorHandler(501), false);

    std::string target = requestLine.substr(firstSpace + 1, (secondSpace - firstSpace - 1));
    if (target.empty() || !isValidTarget(target))
        return (errorHandler(400), false);
    
    std::string version = requestLine.substr(secondSpace + 1);
    if (version.empty() || !isValidVersion(version))
        return (errorHandler(400), false);

    if (version != "HTTP/1.1")
        return (errorHandler(505), false);
    
    _httpRequest.setRequest(method, target, version);
    _state = HEADERS;
    
    return (true);
}

bool Parser::isValidHeaderNameAndValue(const std::string& name, std::string& value)
{
    if (strCmpCaseInsensitive(name, "host") && _hasHost == false)
    {
        if (_hasHost)
            return (errorHandler(400), false);
        _hasHost = true;
    }
            
    else if (strCmpCaseInsensitive(name, "content-length"))
    {
        if (_hasContentLength || _isChunked)
            return (errorHandler(400), false);
        _hasContentLength = true;
        size_t contentLengthNumber;
        if (!parseContentLength(value, contentLengthNumber))
            return (errorHandler(400), false);
        _contentLength = contentLengthNumber;
    }

    else if (strCmpCaseInsensitive(name, "transfer-encoding"))
    {
        if (_isChunked || _hasContentLength)
           return (errorHandler(400), false);
        if (strCmpCaseInsensitive(value, "gzip") ||
            strCmpCaseInsensitive(value, "compress") ||
            strCmpCaseInsensitive(value, "deflate")
        )
            return (errorHandler(501), false);
        else if (value.empty() || !strCmpCaseInsensitive(value, "chunked"))
            return (errorHandler(400), false);
        _isChunked = true;
    }

    return (true);
}

static bool extractNameAndValue(std::string& name, std::string&value, const std::string& toExtract)
{
    size_t findColon = toExtract.find(":");

    if (findColon == std::string::npos)
        return (false);

    name = toExtract.substr(0, findColon);
    if (!isValidChars(name))
        return (false);

    value = toExtract.substr(findColon + 1);
    value = ft_trim(value);
    if (!isValidHeaderValue(value))
        return (false);
   
    return (true);   
}

bool Parser::parseHeaders()
{
    std::string headerLine;
    if (!extractLine(headerLine))
        return (false);

    if (headerLine.empty())
    {
        if (!_hasHost)
            return (errorHandler(400), false);
        if (_isChunked)
            _state = CHUNK_SIZE;
        else if (_hasContentLength && _contentLength > 0)
            _state = FIXED_BODY;
        else
            _state = FINISHED;
        return (true);
    }
    
    std::string name;
    std::string value;

    if (!extractNameAndValue(name, value, headerLine))
        return (errorHandler(400), false);

    if (!isValidHeaderNameAndValue(name, value))
        return (false);

    _httpRequest.setHeader(name, value);

    if (_contentLength > _maximumBodySize)
        return (errorHandler(413), false);

    return (true);
}

bool Parser::parseFixedBody()
{
    if (_contentLength > _incompleteBuffer.length())
        return (false);

    _httpRequest.setBody(_incompleteBuffer, _contentLength);
    _incompleteBuffer.erase(0, _contentLength);
    _state = FINISHED;

    return (true);
}

bool Parser::parseChunkSize()
{
    std::string chunkSizeHex;
    if (!extractLine(chunkSizeHex))
        return (false);

    if (!isValidChunkSizeHex(chunkSizeHex))
        return (errorHandler(400), false);

    char* end;
    errno = 0;

    long chunkSizeDec = std::strtol(chunkSizeHex.c_str(), &end, 16);
    if (errno == ERANGE || *end != '\0' || end == chunkSizeHex.c_str())
        return (errorHandler(400), false);
    else
        _currentChunkSize = static_cast<size_t>(chunkSizeDec);

    _bodyBytesReceived += _currentChunkSize;
    if (_bodyBytesReceived > _maximumBodySize)
            return (errorHandler(413), false);

    if (_currentChunkSize == 0)
    {
        if (strCmpCaseInsensitive(_incompleteBuffer.substr(0, 2), CRLF))
        {
            _incompleteBuffer.erase(0, 2);
            _state = FINISHED;
        }
        else
            _state = TRAILERS;
    }
    else
        _state = CHUNK_BODY;
   
    return (true);
}

bool Parser::parseChunkBody()
{
    if (_incompleteBuffer.size() < _currentChunkSize + 2)
        return (false);
    _httpRequest.setBody(_incompleteBuffer, _currentChunkSize);
    _incompleteBuffer.erase(0, _currentChunkSize);

    if (!strCmpCaseInsensitive(_incompleteBuffer.substr(0, 2), CRLF))
        return (errorHandler(400), false);
    else
        _incompleteBuffer.erase(0, 2);

    _state = CHUNK_SIZE;
    return (true);
}

bool Parser::parseTrailers()
{   
    std::string trailerLine;
    if (!extractLine(trailerLine))
        return (false);

    else if (trailerLine.empty())
    {
        _state = FINISHED;
        return (true);
    }
    else
    {
        std::string name;
        std::string value;

        if (!extractNameAndValue(name, value, trailerLine))
            return (errorHandler(400), false);
    }

    return (true);
}

const HttpRequest Parser::getHttpRequest() const
{
    return (_httpRequest);
}

void Parser::setMaximumBodySize(std::size_t limit)
{
    _maximumBodySize = limit;
}

void Parser::resetParser()
{
    _httpRequest.resetHttpRequest();
    _result._parsingStatus = INCOMPLETE;
    _result._errorStatusCode = 0;
    _state = REQUEST_LINE;

    _contentLength = 0;
    _bodyBytesReceived = 0;
    _currentChunkSize = 0;
    
    _hasHost = false;
    _hasContentLength = false;
    _isChunked = false; 
}