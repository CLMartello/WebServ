#include "FileSysInterface.hpp"

FileResult handleFileRequest(const LocationConfig& loc, const std::string& method, const std::string& path, const std::string& query, const std::string& body)
{
	(void)query; //parameter is used for CGI
	FileResult res;

	// decode the path and refuse anything unsafe
	std::string decoded;
	if (!urlDecode(path, decoded))
	{
		res.status = 400;
		return res;
	}
	if (decoded.empty() || decoded[0] != '/' || hasDotDot(decoded))
	{
		res.status = 400;
		return res;
	}

	const std::string filePath = loc.getRoot() + decoded;

	if (method == "POST")
	{
		const std::string& locPath = loc.getPath();
		std::string rawName = path.substr(locPath.size());
		if (!rawName.empty() && rawName[0] == '/')
			rawName.erase(0, 1);

		std::string name;
		if (rawName.empty() || !urlDecode(rawName, name))
		{
			res.status = 400;
			return res;
		}
		res = uploadFile(loc, name, body);
		if (res.status == 201)
		{
			res.location = locPath;
			if (!locPath.empty() && locPath[locPath.size() - 1] != '/')
				res.location += "/";
			res.location += urlEncode(name);
		}
		return res;
	}

	PathType type = getPathType(filePath);
	if (type != PATH_FILE && type != PATH_DIRECTORY)
	{
		res.status = (type == PATH_NOT_FOUND) ? 404 : 403;
		return res;
	}

	if (method == "GET")
		res = (type == PATH_DIRECTORY) ? serveDirectory(filePath, path, loc) : serveFile(filePath);

	else if (method == "DELETE")
	{
		if (type == PATH_DIRECTORY)
			res.status = 403;
		else
			res = deleteFile(filePath);
	}
	else
		res.status = 405;

	return res;
}