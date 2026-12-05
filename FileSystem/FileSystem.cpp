#include "FileSystem.hpp"

struct dirEntry{
	std::string	name;
	bool		isDir;
};

static std::string htmlEscape(const std::string& str);
static bool urlDecode(const std::string& in, std::string& out);
static std::string urlEncode(const std::string& str);
static bool hasDotDot(const std::string& str);
static bool entryLess(const dirEntry& a, const dirEntry& b);

FileResult handleFileRequest(const ServerConfig& server, const std::string& method, const std::string& uri)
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
	// else if (method == "POST")
	// 	uploadFile();

	return res;
}

FileResult serveDirectory(const std::string& path,const std::string& uri, const LocationConfig& loc)
{
	FileResult res;
	res.status = 403;
	const std::vector<std::string>& indexes = loc.getIndex();

	for (size_t i = 0; i < indexes.size(); i++)
	{
		std::string wholePath = path + "/" + indexes[i];
		if (getPathType(wholePath) == PATH_FILE)
			return serveFile(wholePath);
	}

	if (!loc.hasAutoIndex())
		return res;

	DIR* dir = opendir(path.c_str());
	if (!dir)
		return res;

	std::vector<dirEntry> entries;
	struct dirent* ent;
	while ((ent = readdir(dir)) != NULL)
	{
		std::string name = ent->d_name;
		if (name == ".." || name == ".")
			continue;
		dirEntry e;
		e.name = name;
		e.isDir = (getPathType(path + "/" + name) == PATH_DIRECTORY);
		entries.push_back(e);
	}
	closedir(dir);

	std::sort(entries.begin(), entries.end(), entryLess);

	res.status = 200;
	res.contentType = "text/html";
	res.body = "<html><body><h1>Index of " + htmlEscape(uri) + "</h1><ul>\n";
	for (size_t i = 0; i < entries.size(); i++)
	{
		std::string suffix = entries[i].isDir ? "/" : "";
		res.body += "<li><a href=\"" + urlEncode(entries[i].name) + suffix + "\">" + htmlEscape(entries[i].name) + suffix + "</a></li>\n";
	}
	res.body += "</ul></body></html>\n";
	return res;
}

FileResult serveFile(const std::string& path)
{
	FileResult res;
	res.status = 200;
	if (!readFileBinary(path, res.body))
	{
		res.status = 403;
		return res;
	}
	res.contentType = getContentType(path);
	return res;
}

FileResult deleteFile(const std::string& path)
{
	FileResult res;

	if (unlink(path.c_str()) == 0)
		res.status = 204;
	else if(errno == ENOENT)
		res.status = 404;
	else if (errno == EACCES || errno == EPERM || errno == EISDIR)
		res.status = 403;
	else
		res.status = 500;
	return res;
}

bool buildPath(const ServerConfig& server, const LocationConfig& loc, const std::string& uri, std::string& path, std::string& query)
{
	std::string	rawPath = uri;
	size_t	query_start = uri.find('?');
	query.clear();

	if (query_start != std::string::npos) //find out what is path and what is query
	{
		rawPath = uri.substr(0, query_start);
		query = uri.substr(query_start + 1);
	}

	std::string	decoded;
	if (!urlDecode(rawPath, decoded)) // decode path
		return false;

	if (decoded.empty() || decoded[0] != '/' || hasDotDot(decoded)) // security checks: path cannot be out of the server's domain
		return false;

	path = server.getRootFor(loc) + decoded;
	return true;
}

PathType getPathType(const std::string& path)
{
	struct stat st;

	if (stat(path.c_str(), &st) != 0)
	{
		if (errno == EACCES) //EACCES means you cannot access a parent folder
			return PATH_FORBIDDEN;
		return PATH_NOT_FOUND;
	}

	if (S_ISDIR(st.st_mode))
	{
		if (access(path.c_str(), X_OK | R_OK) != 0)
			return PATH_FORBIDDEN;
		return PATH_DIRECTORY;
	}

	if (S_ISREG(st.st_mode))
	{
		if (access(path.c_str(), R_OK) != 0)
			return PATH_FORBIDDEN;
		return PATH_FILE;
	}

	return PATH_OTHER;
}

std::string getContentType(const std::string& path)
{
	static std::map<std::string, std::string> types;

	types["html"]	= "text/html";
	types["htm"]	= "text/html";
	types["css"]	= "text/css";
	types["js"]		= "application/javascript";
	types["txt"]	= "text/plain";
	types["png"]	= "image/png";
	types["jpg"]	= "image/jpeg";
	types["jpeg"]	= "image/jpeg";
	types["gif"]	= "image/gif";
	types["ico"]	= "image/x-icon";
	types["pdf"]	= "application/pdf";

	size_t slash = path.find_last_of('/');
	size_t dot = path.find_last_of('.');
	if (dot == std::string::npos || (slash != std::string::npos && dot < slash))
		return "application/octet-stream"; //no extension

	std::string ext = path.substr(dot + 1);
	for (size_t i = 0; i < ext.size(); i++)
		ext[i] = std::tolower(static_cast<unsigned char>(ext[i]));

	std::map<std::string, std::string>::const_iterator it = types.find(ext);
	if (it == types.end())
		return "application/octet-stream";
	return it->second;
}

bool readFileBinary(const std::string& path, std::string& body)
{
	std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);
	if (!file.is_open())
		return false;
	std::stringstream buffer;
	buffer << file.rdbuf();
	body = buffer.str();
	return true;
}

// Utils
static std::string htmlEscape(const std::string& str)
{
	std::string out;
	for (size_t i = 0; i < str.size(); i++)
	{
		switch(str[i])
		{
			case '&':	out += "&amp;"; break;
			case '<':	out += "&lt;"; break;
			case '>':	out += "&gt;"; break;
			case '"':	out += "&quot;"; break;
			case '\'':	out += "&#39;"; break;
			default:	out += str[i];
		}
	}
	return out;
}

static bool urlDecode(const std::string& in, std::string& out)
{
	out.clear();
	for (size_t i = 0; i < in.size(); i++)
	{
		if (in[i] != '%')//ordinary character. Goes into <out>
		{
			out += in[i];
			continue;
		}
		if (i + 2 >= in.size()) //not enough characters after '%'
			return false;
		if (!std::isxdigit(in[i + 1]) || !std::isxdigit(in[i + 2])) //checks if the two characters after '%' are hexadecimal digits (i.e. from 0 to f/F)
			return false;

		char hex[3] = {in[i + 1], in[i + 2], '\0'};
		char c = static_cast<char>(std::strtol(hex, NULL, 16)); //convert from base-16 to base-10 long int
		if (c == '\0') //this means %00, which is not valid
			return false;
		out += c;
		i += 2;
	}
	return true;
}

static std::string urlEncode(const std::string& str)
{
	static const char* hex = "0123456789ABCDEF";
	std::string out;

	for (size_t i = 0; i < str.size(); i++)
	{
		unsigned char c = static_cast<unsigned char>(str[i]);
		if (std::isalnum(c) || c == '-' || c == '.' || c == '_' || c == '~')
			out += static_cast<char>(c);
		else
		{
			out += '%';
			out += hex[c >> 4];
			out += hex[c & 15];
		}
	}
	return out;
}

//check if a segment between slashes is just a "..", which would be a security vulnerability
static bool hasDotDot(const std::string& str)
{
	size_t start = 0;
	while (start <= str.size())
	{
		size_t end = str.find('/', start);
		if (end == std::string::npos)
			end = str.size();
		if (str.compare(start, end - start, "..") == 0)
			return true;
		start = end + 1;
	}
	return false;
}

static bool entryLess(const dirEntry& a, const dirEntry& b)
{
	if (a.isDir != b.isDir)
		return a.isDir;
	return a.name < b.name;
}