#include "HttpUtils.hpp"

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