#include "Cgi.hpp"

static std::string headerToEnvName(const std::string& header);
static int checkScript(const LocationConfig& loc, const std::string& scriptPath, std::string& interpreter);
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

FileResult runCgi(const LocationConfig& loc, const CgiRequest& req)
{
	FileResult res;
	std::string interpreter;
	int status = checkScript(loc, req.scriptPath, interpreter);
	if (status != 0)
	{
		res.status = status;
		return res;
	}

	std::vector<std::string> env = buildEnv(req);
	std::vector<char*> envp = toEnvp(env);

	int	inPipe[2], outPipe[2];
	if (pipe(inPipe) != 0)
	{
		res.status = 500;
		return res;
	}
	if (pipe(outPipe) != 0)
	{
		close(inPipe[0]); close(inPipe[1]);
		res.status = 500;
		return res;
	}

	std::string output;

	pid_t	pid = fork();
	if (pid < 0)
	{
		close(inPipe[0]);
		close(inPipe[1]);
		close(outPipe[0]);
		close(outPipe[1]);
		res.status = 500;
		return res;
	}

	if (pid == 0)
	{
		if (dup2(inPipe[0], 0) < 0 || dup2(outPipe[1], 1) < 0)
		{
			close(inPipe[0]); close(inPipe[1]);
			close(outPipe[0]); close(outPipe[1]);
			perror("dup2 failed");
			_exit(EXIT_FAILURE);
		}

		char* const args[] = {
			const_cast<char*>(interpreter.c_str()),
			const_cast<char*>(req.scriptPath.c_str()),
			NULL
		};

		for (int fd = 3; fd < 1024; ++fd)
			close(fd);

		execve(interpreter.c_str(), args, &envp[0]);
		perror("execve failed");
		_exit(127);
	}


	close(inPipe[0]);
	close(outPipe[1]);

	if (!req.body.empty())
		write(inPipe[1], req.body.data(), req.body.size());
	close(inPipe[1]);

	time_t deadline = time(NULL) + CGI_TIMEOUT;
	bool timedOut = false;

	char buf[4096];
	while (true)
	{
		int timeLeft = static_cast<int>(deadline - time(NULL));
		if (timeLeft <= 0)
		{
			timedOut = true;
			break;
		}

		struct pollfd pfd;
		pfd.fd = outPipe[0];
		pfd.events = POLLIN;
		pfd.revents = 0;

		int r = poll(&pfd, 1, timeLeft *1000);
		if (r == 0)
		{
			timedOut = true;
			break;
		}
		if (r < 0)
			break;

		ssize_t n =read(outPipe[0], buf, sizeof(buf));
		if (n <= 0)
			break;
		output.append(buf, n);
	}
	close(outPipe[0]);

	if (timedOut)
		kill(pid, SIGKILL);

	int wstatus = 0;
	waitpid(pid, &wstatus, 0);
	if (timedOut)
	{
		res.status = 504;
		return res;
	}
	bool failed = (!WIFEXITED(wstatus) || WEXITSTATUS(wstatus) != 0);

	res = parseCgiOutput(output);
	if (failed && output.empty())
		res.status = 502;
	return res;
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

int checkScript(const LocationConfig& loc, const std::string& scriptPath, std::string& interpreter)
{
	if (!findInterpreter(loc, scriptPath, interpreter))
		return 500;

	PathType t = getPathType(scriptPath);
	if (t == PATH_NOT_FOUND)
		return 404;
	if (t != PATH_FILE)
		return 403;

	if (access(interpreter.c_str(), X_OK) != 0)
		return 502;

	return 0;
}

static bool findInterpreter(const LocationConfig& loc, const std::string& scriptPath, std::string& interpreter)
{
	size_t slash = scriptPath.find_last_of('/');
	size_t dot = scriptPath.find_last_of('.');
	//       no dot found               dot and slash are found, but slash comes after
	if (dot == std::string::npos || (slash != std::string::npos && dot < slash))
		return false;

	const std::string ext = scriptPath.substr(dot); //".py"

	const std::map<std::string, std::string>& cgi = loc.getCgi();
	std::map<std::string, std::string>::const_iterator it = cgi.find(ext);
	if (it == cgi.end())
		return false;
	interpreter = it->second;
	return true;
}

static std::string toString(size_t n)
{
	std::ostringstream oss;
	oss << n;
	return oss.str();
}