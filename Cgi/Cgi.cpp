#include "Cgi.hpp"

static std::string headerToEnvName(const std::string& header);
static bool findInterpreter(const LocationConfig& loc, const std::string& scriptPath, std::string& interpreter);
static std::string toString(size_t n);

std::vector<std::string> buildEnv(const CgiRequest& req)
{
	std::vector<std::string> env;

	/*Headers*/
	for (std::map<std::string, std::string>::const_iterator it = req.headers.begin(); it != req.headers.end(); ++it)
	{
		if (it->first == "content-type")
			env.push_back("CONTENT_TYPE=" + it->second);
		else if (it->first == "content_length")
			continue;
		else
			env.push_back(headerToEnvName(it->first) + "=" + it->second);
	}

	/*Other contextual environment, retrieved from req*/
	env.push_back("REQUEST_METHOD=" + req.method);
	env.push_back("SCRIPT_NAME=" + req.scriptName);
	env.push_back("SCRIPT_FILENAME=" + req.scriptPath);
	env.push_back("QUERY_STRING=" + req.query);
	env.push_back("CONTENT_LENGTH=" + toString(req.body.size()));
	env.push_back("REMOTE_ADDR=" + req.remoteAddr);
	env.push_back("SERVER_NAME=" + req.serverName);
	env.push_back("SERVER_PORT=" + toString(req.serverPort));

	/*Unchanging environment, same across all requests*/
	env.push_back("GATEWAY_INTERFACE=CGI/1.1");
	env.push_back("SERVER_PROTOCOL=HTTP/1.1");
	env.push_back("SERVER_SOFTWARE=WebServ/1.0");
	env.push_back("REDIRECT_STATUS=200");
	env.push_back("PATH=/usr/bin:/bin");

	return env;
}

std::vector<char*> toEnvp(std::vector<std::string>& env)
{
	std::vector<char*> envp;
	for (size_t i = 0; i < env.size(); i++)
		envp.push_back(const_cast<char*>(env[i].c_str()));
	envp.push_back(NULL);
	return envp;
}

FileResult parseCgiOutput(const std::string& raw)
{
	FileResult res;

	size_t separator = raw.find("\r\n\r\n");
	size_t sepLen = 4;
	size_t altSeparator = raw.find("\n\n");

	if (separator == std::string::npos && altSeparator == std::string::npos)
	{
		res.status = 502;
		return res;
	}
	if (altSeparator != std::string::npos && altSeparator < separator)
	{
		separator = altSeparator;
		sepLen = 2;
	}

	res.status = 200;
	res.body = raw.substr(separator + sepLen);

	std::istringstream headers(raw.substr(0, separator));
	std::string line;
	while (std::getline(headers, line))
	{
		if (!line.empty() && line[line.size() -1] == '\r')
			line.erase(line.size() - 1);
		size_t colon = line.find(':');
		if (colon == std::string::npos)
			continue;
		std::string name = line.substr(0, colon);
		size_t value_start = line.find_first_not_of(" \t", colon + 1);
		std::string value = value_start == std::string::npos ? "" : line.substr(value_start);

		for (size_t i = 0; i < name.size(); i++)
			name[i] = std::tolower(static_cast<unsigned char>(name[i]));

		if (name == "content-type")
			res.contentType = value;
		else if (name == "location")
			res.location = value;
		else if (name == "status")
			res.status = std::atoi(value.c_str());
	}

	return res;
}

static std::string headerToEnvName(const std::string& header)
{
	std::string out = "HTTP_";
	for (size_t i = 0; i < header.size(); i++)
	{
		char c = header[i];
		if (c == '-')
			out += '_';
		else
			out += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
	}
	return out;
}

static bool findInterpreter(const LocationConfig& loc, const std::string& scriptPath, std::string& interpreter)
{
	
}

static std::string toString(size_t n)
{
	std::ostringstream oss;
	oss << n;
	return oss.str();
}