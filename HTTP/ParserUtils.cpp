#include "ParserUtils.hpp"

bool isValidChars(std::string& word)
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

bool isValidHeaderValue(std::string& word)
{
    for (size_t i = 0; i < word.length(); i++)
    {
        char c = word[i];

        if ((c < 32 && c != 9) || c == 127)
            return (false);
    }
    return (true);    
}

bool isValidVersion(std::string& version)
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

bool isValidTarget(std::string target)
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

bool strCmpCaseInsensitive(const std::string& string1, const std::string& string2)
{
    if (string1.length() != string2.length())
        return (false);

    for (size_t i = 0; i < string1.length(); i++)
    {
        if (tolower(static_cast<unsigned char>(string1[i])) !=
            tolower(static_cast<unsigned char>(string2[i])))
            return (false);
    }

    return (true);
}

std::string ft_trim(std::string& word)
{
    size_t start = word.find_first_not_of(" \t");

    if (start == std::string::npos)
        return ("");

    size_t end = word.find_last_not_of(" \t");

    return (word.substr(start, end - start + 1));
}

bool parseContentLength(const std::string& value, size_t& result)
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

bool isValidChunkSizeHex(const std::string& chunkSizeHex)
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