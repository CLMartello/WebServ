#include "Parser.hpp"

Parser::Parser()
    :   _state(REQUEST_LINE)
        // _contentLength(0),
        // _bodyBytesReceived(0),
        // _currentChunkSize(0),
        // _maximumBodySize(0),
        // _hasContentLength(false),
        // _isChunked(false)   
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
        std::cout << "State: " << _state << std::endl;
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

static bool isValidMethod(std::string& method)
{
    if (method.empty())
        return (false);

    const std::string special = "!#$%&'*+-.^_`|~";

    for (size_t i = 0; i < method.length(); i++)
    {
        char c = method[i];

        if (
            (!(c >= 'A' && c <= 'Z') &&
            !(c >= 'a' && c <= 'z') &&
            !(c >= '0' && c <= '9')) ||
            (special.find(c) !=  std::string::npos)
        )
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

bool Parser::parseRequestLine()
{
    std::cout << "Incomplete buffer: " << _incompleteBuffer << std::endl;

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
    std::string target = requestLineParse.substr(firstSpace + 1, (secondSpace - firstSpace - 1));

    if (!isValidMethod(method) || target.empty())
        return (errorHandler(400), false);

    if (method != "GET" && method != "POST" && method != "DELETE")
        return (errorHandler(501), false); //501 not implemented

    //talvez add isValidTarget() depois
    
    std::string version = requestLineParse.substr(secondSpace + 1);
    if (version.empty() || !isValidVersion(version))
        return (errorHandler(400), false);

    if (version != "HTTP/1.0" && version != "HTTP/1.1")
        return (errorHandler(505), false); //505 http version not supported

    std::cout << "Method is: " << method << std::endl;
    std::cout << "Target is: " << target << std::endl;
    std::cout << "Version is: " << version << std::endl;
    
    _httpRequest.setRequest(method, target, version);
    return (true);
}

bool Parser::parseHeaders() {
    std::cout << "Incomplete buffer: " << _incompleteBuffer << std::endl;
    return (false);
}

bool Parser::parseFixedBody() {

    return (false);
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