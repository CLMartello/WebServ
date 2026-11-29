#ifndef FILESYSTEM_HPP
#define FILESYSTEM_HPP

#include "../Server_Configuration/includes/ServerConfig.hpp"
#include "../Server_Configuration/includes/LocationConfig.hpp"
#include <string>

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
	std::string	contentType
};

// returns FALSE if the URI is malformed or not safe, TRUE otherwise
// On success, <path> holds the file path and <query> holds the query
bool	buildPath(const ServerConfig& server, const LocationConfig& loc, const std::string& uri,
					std::string& path, std::string& query);
PathType getPathType(const std::string& path);
std::string getContentType(const std::string& path);
bool readFileBinary(const std::string& path, std::string& body);
FileResult serveFile(const std::string& path);
#endif