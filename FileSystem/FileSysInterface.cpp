#include "FileSysInterface.hpp"

FileResult handleFileRequest(const LocationConfig& loc, const std::string& method, const std::string& uri, const std::string& path, const std::string& query, const std::string& body)
{
	(void)query; //parameter is used for CGI
	FileResult res;

	if (method == "POST")
	{
		const std::string& locPath = loc.getPath();
		
		std::string rawName = uri.substr(locPath.size());
		if (!rawName.empty() && rawName[0] == '/')
			rawName.erase(0, 1); // get rid of leading '/'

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
			if (locPath[locPath.size() - 1] != '/')
				res.location += "/";
			res.location += urlEncode(name);
		}
		return res;
	}

	PathType typeRes = getPathType(path);
	if (typeRes != PATH_FILE && typeRes != PATH_DIRECTORY)
	{
		res.status = (typeRes == PATH_NOT_FOUND) ? 404 : 403;
		return res;
	}

	if (method == "GET")
		res = (typeRes == PATH_DIRECTORY) ? serveDirectory(path, uri, loc) : serveFile (path);
	else if (method == "DELETE")
	{
		if (typeRes == PATH_DIRECTORY)
			res.status = 403;
		else
			res = deleteFile(path);
	}

	return res;
}