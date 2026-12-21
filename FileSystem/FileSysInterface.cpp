#include "FileSysInterface.hpp"

FileResult handleFileRequest(const ServerConfig& server, const std::string& method, const std::string& uri, const std::string& body)
{
	FileResult res;

	const LocationConfig* loc = server.findLocation(uri);
	if (!loc)
	{
		res.status = 404;
		return res;
	}

	if (loc->getRedirectCode() != 0)
	{
		res.status = loc->getRedirectCode();
		res.location = loc->getRedirectTarget();
		return res;
	}

	if (!loc->isMethodAllowed(method))
	{
		res.status = 405;
		return res;
	}

	std::string path, query;
	if(!buildPath(server, *loc, uri, path, query))
	{
		res.status = 400;
		return res;
	}

	if (method == "POST")
	{
		const std::string& locPath = loc->getPath();
		std::string rawName = (uri.size() >= locPath.size()) ? uri.substr(locPath.size()) : "";

		size_t q = rawName.find('?');
		if (q != std::string::npos)
			rawName.erase(q); //get rid of query part
		if (!rawName.empty() && rawName[0] == '/')
			rawName.erase(0, 1); // get rid of leading '/'

		std::string name;
		if (rawName.empty() || !urlDecode(rawName, name))
		{
			res.status = 400;
			return res;
		}

		res = uploadFile(*loc, name, body);
		if (res.status == 201 || res.status == 200)
		{
			res.location = locPath;
			if (!locPath.empty() && locPath[locPath.size() - 1] != '/')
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
		res = (typeRes == PATH_DIRECTORY) ? serveDirectory(path, uri, *loc) : serveFile (path);
	else if (method == "DELETE")
	{
		if (typeRes == PATH_DIRECTORY)
			res.status = 403;
		else
			res = deleteFile(path);
	}

	return res;
}