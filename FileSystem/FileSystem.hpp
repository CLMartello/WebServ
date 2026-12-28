#ifndef FILESYSTEM_HPP
#define FILESYSTEM_HPP

#include "../Server_Configuration/includes/ServerConfig.hpp"
#include "../Server_Configuration/includes/LocationConfig.hpp"
#include <string>
#include <fstream>
#include <cstdio>
#include <sstream>
#include <cstdlib>
#include <cctype>
#include <unistd.h>
#include <cerrno>
#include <sys/stat.h>
#include <dirent.h>
#include <algorithm>
#include <map>
#include <utility>
#include <vector>

enum PathType
{
	PATH_NOT_FOUND, //404
	PATH_FORBIDDEN, //403
	PATH_FILE,
	PATH_DIRECTORY,
	PATH_OTHER //403
};

struct FileResult
{
	int												status;
	std::string										body;
	std::string										contentType;
	std::string										location;
	std::vector<std::pair<std::string, std::string> >	headers;

	FileResult() : status(500) {}
};

struct dirEntry{
	std::string	name;
	bool		isDir;
};

// main functions
FileResult		serveDirectory(const std::string& path, const std::string& uri, const LocationConfig& loc);
FileResult		serveFile(const std::string& path);
FileResult		deleteFile(const std::string& path);
FileResult		uploadFile(const LocationConfig& loc, const std::string& name, const std::string& body);

// Path functions
bool			buildPath(const ServerConfig& server, const LocationConfig& loc, const std::string& uri,
						std::string& path, std::string& query);// returns FALSE if the URI is malformed or not safe, TRUE otherwise.On success, <path> holds the file path and <query> holds the query
PathType		getPathType(const std::string& path);

// Misc
std::string		getContentType(const std::string& path);
bool			readFileBinary(const std::string& path, std::string& body);

// Utils
std::string		htmlEscape(const std::string& str);
bool			urlDecode(const std::string& in, std::string& out);
std::string		urlEncode(const std::string& str);
bool			hasDotDot(const std::string& str);
bool			entryLess(const dirEntry& a, const dirEntry& b);//orders entries alphabetically
#endif