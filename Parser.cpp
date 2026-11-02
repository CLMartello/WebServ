#include "Parser.hpp"

Parser::Parser()
    :   _state(REQUEST_LINE),
        _contentLength(0),
        _bodyBytesReceived(0),
        // _currentChunkSize(0),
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
        //std::cout << "State in the Parse Function: " << _state << std::endl;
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

static bool strCmpCaseInsensitive(std::string string1, std::string string2)
{
    if (string1.length() != string2.length())
        return (false);

    for (size_t i = 0; i < string1.length(); i++)
    {
        if (tolower(string1[i]) != tolower(string2[i]))
            return (false);
    }

    return (true);
}

static bool isValidHeaderValue(std::string& word)
{
    if (word.empty())
        return (false);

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

bool Parser::parseRequestLine()
{
    //std::cout << "Incomplete buffer of Request Line: " << _incompleteBuffer << std::endl;

    size_t pos = _incompleteBuffer.find(CRFL);

    if (pos == std::string::npos)
        return (false);

    std::string requestLineParse = _incompleteBuffer.substr(0, pos);
    _incompleteBuffer.erase(0, pos + 2);
    _state = HEADERS;

    size_t firstSpace = requestLineParse.find(' ');
    size_t secondSpace = requestLineParse.find(' ', firstSpace + 1);

    if (firstSpace == std::string::npos || secondSpace == std::string::npos)
        return (errorHandler(400), false); //400 bad request

    std::string method = requestLineParse.substr(0, firstSpace);
    if (!isValidChars(method))
        return (errorHandler(400), false);
    if (method != "GET" && method != "POST" && method != "DELETE")
        return (errorHandler(501), false); //501 not implemented

    std::string target = requestLineParse.substr(firstSpace + 1, (secondSpace - firstSpace - 1));
    if (target.empty() || !isValidTarget(target))
        return (errorHandler(400), false);
    
    std::string version = requestLineParse.substr(secondSpace + 1);
    if (version.empty() || !isValidVersion(version))
        return (errorHandler(400), false);

    if (version != "HTTP/1.1") //&& version != "HTTP/1.0") maybe it does not support HTTP/1.0
        return (errorHandler(505), false); //505 http version not supported

    std::cout << "Method is: " << method << std::endl;
    std::cout << "Target is: " << target << std::endl;
    std::cout << "Version is: " << version << std::endl;
    
    _httpRequest.setRequest(method, target, version);
    return (true);
}

static std::string ft_trim(std::string word)
{
    size_t start = word.find_first_not_of(" \t");

    if (start == std::string::npos)
        return ("");

    size_t end = word.find_last_not_of(" \t");

    return (word.substr(start, end - start + 1));
}

bool parseContentLength(std::string value, size_t& result)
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

bool Parser::isValidHeaderNameAndValue(std::string name, std::string value)
{
    if (strCmpCaseInsensitive(name, "host") && _hasHost == false)
    {
        if (_hasHost)
            return (false);
        _hasHost = true;
    }
            
    else if (strCmpCaseInsensitive(name, "content-length"))
    {
        if (_hasContentLength || _isChunked)
            return (false);
        _hasContentLength = true;
        size_t contentLengthNumber;
        if (!parseContentLength(value, contentLengthNumber))
            return (false);
        _contentLength = contentLengthNumber;
    }

    else if (strCmpCaseInsensitive(name, "transfer-encoding"))
    {
        if (_isChunked || _hasContentLength)
           return (false);
        if (!strCmpCaseInsensitive(value, "chunked"))
            return (false);    
        _isChunked = true;
    }
    return (true);
}

bool Parser::parseHeaders() {
    //std::cout << "Incomplete buffer of Headers: " << _incompleteBuffer << std::endl;

    size_t pos = _incompleteBuffer.find("\r\n\r\n");

    if (pos == std::string::npos)
        return (false);

    std::string headersLineParse = _incompleteBuffer.substr(0, pos + 2);
    _incompleteBuffer.erase(0, pos + 4);

    while (headersLineParse.length() > 0)
    {
        size_t findCRLF = headersLineParse.find(CRFL);
        std::string line = headersLineParse.substr(0, findCRLF);
        headersLineParse.erase(0, findCRLF + 2);

        size_t findColon = line.find(":");

        if (findColon == std::string::npos)
            return (errorHandler(400), false);

        std::string name = line.substr(0, findColon);
        if (!isValidChars(name))
            return (errorHandler(400), false);
        std::cout << "The name is: " << name << std::endl;            

        std::string value = line.substr(findColon + 1);
        value = ft_trim(value);
        if (!isValidHeaderValue(value))
            return (errorHandler(400), false);          
        std::cout << "The value is: " << value << std::endl;

        if (!isValidHeaderNameAndValue(name, value))
            return (errorHandler(400), false);

        _httpRequest.setHeader(name, value);
    }

    if (_contentLength > _maximumBodySize)
        return (errorHandler(413), false);

    if (_isChunked)
        _state = CHUNK_SIZE;
    else if (_hasContentLength && _contentLength > 0)
        _state = FIXED_BODY;
    else
        _state = FINISHED;

    return (true);
}

bool Parser::parseFixedBody() {

    if (_contentLength > _incompleteBuffer.length())
    {
        _bodyBytesReceived = _incompleteBuffer.length();
        return (false);
    }

    std::string fixedBody = _incompleteBuffer.substr(0, _contentLength);
    _incompleteBuffer.erase(0, _contentLength);

    _httpRequest.setBody(fixedBody);
    _state = FINISHED;

    return (true);

}

bool Parser::parseChunkSize() {
    return (false);
}

bool Parser::parseChunkData() {
    return (false);
}

bool Parser::parseChunkEnd() {
    return (false);
}

bool Parser::parseTrailers() {
    return (false);
}