#ifndef PARSERUTILS_HPP

#define PARSERUTILS_HPP

# include <string>
# include <cctype>
# include <climits>

bool isValidChars(std::string& word);
bool isValidHeaderValue(std::string& word);
bool isValidVersion(std::string& version);
bool isValidTarget(std::string target);
bool strCmpCaseInsensitive(const std::string& string1, const std::string& string2);
std::string ft_trim(std::string& word);
bool parseContentLength(const std::string& value, size_t& result);
bool isValidChunkSizeHex(const std::string& chunkSizeHex);

#endif