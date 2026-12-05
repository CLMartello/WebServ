#ifndef FILESYSTEM_HPP
#define FILESYSTEM_HPP

#include "../Server_Configuration/includes/ServerConfig.hpp"
#include "../Server_Configuration/includes/LocationConfig.hpp"
#include <string>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cctype>
#include <unistd.h>
#include <cerrno>
#include <sys/stat.h>
#include <dirent.h>
#include <algorithm>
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
	int			status;
	std::string	body;
	std::string	contentType;
	std::string	location;

	FileResult() : status(500) {}
};

// This function is supposed to be the single interface of this component. Through this the event loop
// can request anything from the FileSystem and obtain statuses, type of content and the actual body if the response
FileResult		handleFileRequest(const ServerConfig& server, const std::string& method, const std::string& uri);

// main functions
FileResult		serveDirectory(const std::string& path, const std::string& uri, const LocationConfig& loc);
FileResult		serveFile(const std::string& path);
FileResult		deleteFile(const std::string& path);

// Path functions

	// returns FALSE if the URI is malformed or not safe, TRUE otherwise
	// On success, <path> holds the file path and <query> holds the query
bool			buildPath(const ServerConfig& server, const LocationConfig& loc, const std::string& uri,
					std::string& path, std::string& query);
PathType		getPathType(const std::string& path);

// Misc
std::string		getContentType(const std::string& path);
bool			readFileBinary(const std::string& path, std::string& body);
#endif