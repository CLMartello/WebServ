#include "Parser.hpp"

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

ParseResult Parser::parse(const char* bytes, std::size_t size)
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
        else if (_state == FINISHED)
        {
            _result._parsingStatus = COMPLETE;
            //std::cout << "The incomplete buffer is: " << _incompleteBuffer << std::endl;
            break;
        }
        else if (_state == FAILED)
        {
            _result._parsingStatus = ERROR;
            break;
        }
    }
    //if error or complete, send to http request??
    return (_result);
}

static bool isValidChars(std::string& word)
{
    if (word.empty())
        return (false);

    const std::string special = "!#$%&'*+-.^_`|~";

    for (size_t i = 0; i < word.length(); i++)
    {
        char c = word[i];

        if (!(isalnum(c)) && special.find(c) == std::string::npos)
            return (false);
    }
    return (true);
}

static bool isValidHeaderValue(std::string& word)
{
    for (size_t i = 0; i < word.length(); i++)
    {
        char c = word[i];

        if ((c < 32 && c != 9) || c == 127)
            return (false);
    }
    return (true);    
}

static bool isValidVersion(std::string& version)
{
    if (
        (version.length() != 8) ||
        (version.substr(0, 5) != "HTTP/") ||
        (!std::isdigit(version[5])) ||
        (version[6] != '.') ||
        (!std::isdigit(version[7]))
    )
        return (false);
    return (true);
}

void Parser::errorHandler(int errorNumber)
{
    _result._parsingStatus = ERROR;
    _result._errorStatusCode = errorNumber;
    _state = FAILED;
    std::cout << "The error is: " << errorNumber << std::endl;
}

static bool isValidTarget(std::string target)
{
    if (target[0] == '/')
        return (true);
    else if (strCmpCaseInsensitive(target.substr(0, 7), "http://"))
        return (true);
    else if (strCmpCaseInsensitive(target.substr(0, 8), "https://"))
        return (true);
    else
        return (false);
}

bool Parser::extractLine(std::string& line)
{
    size_t posCRFL = _incompleteBuffer.find(CRFL);

    if (posCRFL == std::string::npos)
        return (false);

    line = _incompleteBuffer.substr(0, posCRFL);
    _incompleteBuffer.erase(0, posCRFL + 2);
    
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

    std::cout << "Method is: " << method << std::endl;
    std::cout << "Target is: " << target << std::endl;
    std::cout << "Version is: " << version << std::endl;
    
    _httpRequest.setRequest(method, target, version);
    _state = HEADERS;
    
    return (true);
}

static std::string ft_trim(std::string& word)
{
    size_t start = word.find_first_not_of(" \t");

    if (start == std::string::npos)
        return ("");

    size_t end = word.find_last_not_of(" \t");

    return (word.substr(start, end - start + 1));
}

static bool parseContentLength(const std::string& value, size_t& result)
{
    result = 0;

    for (size_t i = 0; i < value.length(); i++)
    {
        if (!(isdigit(value[i])))
            return (false);
        
        result = result * 10 + (value[i] - '0');
    }
    if (result > INT_MAX)
        return (false);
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
    std::cout << "The name is: " << name << std::endl;            

    value = toExtract.substr(findColon + 1);
    value = ft_trim(value);
    if (!isValidHeaderValue(value))
        return (false);

    std::cout << "The value is: " << value << std::endl;
    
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
    {
        _bodyBytesReceived = _incompleteBuffer.length();
        return (false);
    }

    _httpRequest.setBody(_incompleteBuffer, _contentLength);
    _incompleteBuffer.erase(0, _contentLength);
    _state = FINISHED;

    _httpRequest.printHttpRequestBody();

    return (true);
}

static bool isValidChunkSizeHex(const std::string& chunkSizeHex)
{
    if (chunkSizeHex.empty())
        return (false);

    const std::string hexLetters = "ABCDEFabcdef";
    
    for (size_t i = 0; i < chunkSizeHex.length(); i++)
    {
        char c = chunkSizeHex[i];

        if (!((c >= '0' && c <= '9') ||
              (c >= 'A' && c <= 'F') ||
              (c >= 'a' && c <= 'f')))
            return (false);
    }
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

    if (_currentChunkSize == 0)
    {
        if (strCmpCaseInsensitive(_incompleteBuffer.substr(0, 2), CRFL))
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
    _httpRequest.setBody(_incompleteBuffer, _currentChunkSize);
    _incompleteBuffer.erase(0, _currentChunkSize);

    if (!strCmpCaseInsensitive(_incompleteBuffer.substr(0, 2), CRFL))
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
        _httpRequest.printHttpRequestBody();
        _state = FINISHED;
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