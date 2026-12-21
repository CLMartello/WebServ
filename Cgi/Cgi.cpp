#include "Cgi.hpp"

static std::string	toLowerCopy(const std::string& s);
static std::string	headerToEnvName(const std::string& header);
static int			checkScript(const LocationConfig& loc, const std::string& scriptPath, std::string& interpreter);
static bool			findInterpreter(const LocationConfig& loc, const std::string& scriptPath, std::string& interpreter);
static void			splitScriptPath(const std::string& scriptPath, std::string& dir, std::string& file);
static bool			parseCgiStatus(const std::string& value, int& outStatus);
static std::string	statusReason(int code);
static std::string	toString(size_t n);

Cgi::Cgi(const LocationConfig& loc, const CgiRequest& req, int clientFd)
	: _loc(loc)
	, _req(req)
	, _clientFd(clientFd)
	, _inFd(-1)
	, _outFd(-1)
	, _pid(-1)
	, _inputOffset(0)
	, _output()
	, _start(0)
	, _done(false)
	, _eofReached(false)
	, _timedOut(false)
	, _childReaped(false)
	, _childFailed(false)
	, _result()
{
}

Cgi::~Cgi()
{
	abort();
}

void Cgi::closeInFd()
{
	if (_inFd >= 0)
	{
		close(_inFd);
		_inFd = -1;
	}
}

void Cgi::closeOutFd()
{
	if (_outFd >= 0)
	{
		close(_outFd);
		_outFd = -1;
	}
}

void Cgi::reapChild(bool blocking)
{
	if (_pid <= 0 || _childReaped)
		return;

	int wstatus = 0;
	int options = blocking ? 0 : WNOHANG;
	pid_t r;
	do
	{
		r = waitpid(_pid, &wstatus, options);
	} while (blocking && r < 0 && errno == EINTR);

	if (r == _pid)
	{
		_pid = -1;
		_childReaped = true;
		_childFailed = (!WIFEXITED(wstatus) || WEXITSTATUS(wstatus) != 0);
	}
	else if (r < 0)
	{
		_pid = -1;
		_childReaped = true;
		_childFailed = true;
	}
}

void Cgi::finalizeIfReady()
{
	if (_done || !_eofReached || !_childReaped)
		return;

	closeInFd();
	closeOutFd();
	if (_childFailed && _output.empty())
	{
		_result = FileResult();
		_result.status = 502;
	}
	else
		_result = parseCgiOutput(_output);
	_done = true;
}

void Cgi::start()
{
	if (_done || _pid > 0 || _outFd >= 0 || _inFd >= 0)
		return;

	_start = time(NULL);

	std::string interpreter;
	int status = checkScript(_loc, _req.scriptPath, interpreter);
	if (status != 0)
	{
		_result.status = status;
		_done = true;
		return;
	}

	std::string scriptDir;
	std::string scriptFile;
	splitScriptPath(_req.scriptPath, scriptDir, scriptFile);

	std::vector<std::string> env = buildEnv(_req);
	std::vector<char*> envp = toEnvp(env);

	int inPipe[2];
	int outPipe[2];
	if (pipe(inPipe) != 0)
	{
		_result.status = 500;
		_done = true;
		return;
	}
	if (pipe(outPipe) != 0)
	{
		close(inPipe[0]);
		close(inPipe[1]);
		_result.status = 500;
		_done = true;
		return;
	}

	if (fcntl(inPipe[1], F_SETFL, O_NONBLOCK) < 0
		|| fcntl(outPipe[0], F_SETFL, O_NONBLOCK) < 0
		|| fcntl(inPipe[1], F_SETFD, FD_CLOEXEC) < 0
		|| fcntl(outPipe[0], F_SETFD, FD_CLOEXEC) < 0)
	{
		close(inPipe[0]);
		close(inPipe[1]);
		close(outPipe[0]);
		close(outPipe[1]);
		_result.status = 500;
		_done = true;
		return;
	}

	signal(SIGPIPE, SIG_IGN);

	pid_t pid = fork();
	if (pid < 0)
	{
		close(inPipe[0]);
		close(inPipe[1]);
		close(outPipe[0]);
		close(outPipe[1]);
		_result.status = 500;
		_done = true;
		return;
	}

	if (pid == 0)
	{
		signal(SIGPIPE, SIG_DFL);
		if (dup2(inPipe[0], STDIN_FILENO) < 0 || dup2(outPipe[1], STDOUT_FILENO) < 0)
		{
			close(inPipe[0]);
			close(inPipe[1]);
			close(outPipe[0]);
			close(outPipe[1]);
			_exit(127);
		}
		if (inPipe[0] > 2)
			close(inPipe[0]);
		if (inPipe[1] > 2)
			close(inPipe[1]);
		if (outPipe[0] > 2)
			close(outPipe[0]);
		if (outPipe[1] > 2)
			close(outPipe[1]);
		for (int fd = 3; fd < 1024; ++fd)
			close(fd);

		if (!scriptDir.empty() && chdir(scriptDir.c_str()) != 0)
			_exit(127);

		char* const args[] = {
			const_cast<char*>(interpreter.c_str()),
			const_cast<char*>(scriptFile.c_str()),
			NULL
		};
		execve(interpreter.c_str(), args, &envp[0]);
		_exit(127);
	}

	close(inPipe[0]);
	close(outPipe[1]);
	_pid = pid;
	_outFd = outPipe[0];
	if (_req.body.empty())
	{
		close(inPipe[1]);
		_inFd = -1;
	}
	else
		_inFd = inPipe[1];
}

int Cgi::getReadFd() const
{
	return _outFd;
}

int Cgi::getWriteFd() const
{
	return _inFd;
}

void Cgi::onWritable()
{
	if (_done || _inFd < 0)
		return;

	if (_inputOffset >= _req.body.size())
	{
		closeInFd();
		return;
	}

	ssize_t n = write(_inFd, _req.body.data() + _inputOffset, _req.body.size() - _inputOffset);
	if (n > 0)
	{
		_inputOffset += static_cast<size_t>(n);
		if (_inputOffset >= _req.body.size())
			closeInFd();
		return;
	}
	closeInFd();
}

void Cgi::onReadable()
{
	if (_done || _outFd < 0)
		return;

	char buf[4096];
	ssize_t n = read(_outFd, buf, sizeof(buf));
	if (n > 0)
	{
		_output.append(buf, static_cast<size_t>(n));
		return;
	}
	if (n == 0)
	{
		closeOutFd();
		_eofReached = true;
		reapChild(false);
		finalizeIfReady();
		return;
	}
	abort();
	_result = FileResult();
	_result.status = 502;
}

bool Cgi::isDone() const
{
	return _done;
}

bool Cgi::hasTimedOut(time_t now) const
{
	if (_done)
		return _timedOut;
	if (_start == 0)
		return false;
	return (now - _start) >= CGI_TIMEOUT;
}

bool Cgi::tryFinish(time_t now)
{
	if (_done)
		return true;

	if (hasTimedOut(now))
	{
		_timedOut = true;
		abort();
		_result = FileResult();
		_result.status = 504;
		return true;
	}

	reapChild(false);
	finalizeIfReady();
	return _done;
}

void Cgi::abort()
{
	closeInFd();
	closeOutFd();
	if (_pid > 0)
	{
		reapChild(false);
		if (_pid > 0)
		{
			kill(_pid, SIGKILL);
			reapChild(true);
		}
	}
	if (!_done)
	{
		_done = true;
		_result = FileResult();
		_result.status = _timedOut ? 504 : 502;
	}
}

std::string Cgi::response() const
{
	std::ostringstream oss;
	oss << "HTTP/1.1 " << _result.status << " " << statusReason(_result.status) << "\r\n";

	if (!_result.contentType.empty())
		oss << "Content-Type: " << _result.contentType << "\r\n";
	if (!_result.location.empty())
		oss << "Location: " << _result.location << "\r\n";

	for (size_t i = 0; i < _result.headers.size(); ++i)
	{
		std::string lower = toLowerCopy(_result.headers[i].first);
		if (lower == "content-length" || lower == "content-type" || lower == "location")
			continue;
		oss << _result.headers[i].first << ": " << _result.headers[i].second << "\r\n";
	}

	oss << "Content-Length: " << _result.body.size() << "\r\n";
	oss << "\r\n";
	oss << _result.body;
	return oss.str();
}

const FileResult& Cgi::getResult() const
{
	return _result;
}

int Cgi::getClientFd() const
{
	return _clientFd;
}

std::vector<std::string> buildEnv(const CgiRequest& req)
{
	std::vector<std::string> env;

	/*Headers*/
	for (std::map<std::string, std::string>::const_iterator it = req.headers.begin(); it != req.headers.end(); ++it)
	{
		std::string lowerName = toLowerCopy(it->first);
		if (lowerName == "content-type")
			env.push_back("CONTENT_TYPE=" + it->second);
		else if (lowerName == "content-length")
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
	env.push_back("SERVER_PORT=" + toString(static_cast<size_t>(req.serverPort)));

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
	envp.reserve(env.size() + 1);
	for (size_t i = 0; i < env.size(); i++)
		envp.push_back(const_cast<char*>(env[i].c_str()));
	envp.push_back(NULL);
	return envp;
}

FileResult runCgi(const LocationConfig& loc, const CgiRequest& req)
{
	Cgi cgi(loc, req, -1);
	cgi.start();
	while (!cgi.isDone())
	{
		struct pollfd pfds[2];
		nfds_t nfds = 0;
		int rfd = cgi.getReadFd();
		int wfd = cgi.getWriteFd();
		if (rfd >= 0)
		{
			pfds[nfds].fd = rfd;
			pfds[nfds].events = POLLIN;
			pfds[nfds].revents = 0;
			++nfds;
		}
		if (wfd >= 0)
		{
			pfds[nfds].fd = wfd;
			pfds[nfds].events = POLLOUT;
			pfds[nfds].revents = 0;
			++nfds;
		}

		int r = (nfds > 0) ? poll(pfds, nfds, 100) : poll(NULL, 0, 10);
		if (r > 0)
		{
			for (nfds_t i = 0; i < nfds; ++i)
			{
				if (pfds[i].fd == wfd && (pfds[i].revents & (POLLOUT | POLLERR | POLLHUP)))
					cgi.onWritable();
				if (pfds[i].fd == rfd && (pfds[i].revents & (POLLIN | POLLHUP | POLLERR)))
					cgi.onReadable();
			}
		}
		cgi.tryFinish(time(NULL));
	}
	return cgi.getResult();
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
	if (altSeparator != std::string::npos && (separator == std::string::npos || altSeparator < separator))
	{
		separator = altSeparator;
		sepLen = 2;
	}

	res.status = 200;
	res.body = raw.substr(separator + sepLen);

	bool hasStatus = false;
	bool hasLocation = false;

	std::istringstream headers(raw.substr(0, separator));
	std::string line;
	while (std::getline(headers, line))
	{
		if (!line.empty() && line[line.size() - 1] == '\r')
			line.erase(line.size() - 1);
		size_t colon = line.find(':');
		if (colon == std::string::npos || colon == 0)
			continue;

		std::string rawName = line.substr(0, colon);
		size_t valueStart = line.find_first_not_of(" \t", colon + 1);
		std::string value = (valueStart == std::string::npos) ? "" : line.substr(valueStart);
		std::string lowerName = toLowerCopy(rawName);

		if (lowerName == "content-type")
			res.contentType = value;
		else if (lowerName == "location")
		{
			res.location = value;
			hasLocation = true;
		}
		else if (lowerName == "status")
		{
			int parsedStatus = 0;
			if (!parseCgiStatus(value, parsedStatus))
			{
				FileResult err;
				err.status = 502;
				return err;
			}
			res.status = parsedStatus;
			hasStatus = true;
		}
		else
			res.headers.push_back(std::make_pair(rawName, value));
	}

	if (!hasStatus && hasLocation)
		res.status = 302;

	return res;
}

static std::string toLowerCopy(const std::string& s)
{
	std::string out = s;
	for (size_t i = 0; i < out.size(); ++i)
		out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
	return out;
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

static int checkScript(const LocationConfig& loc, const std::string& scriptPath, std::string& interpreter)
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
	if (dot == std::string::npos || (slash != std::string::npos && dot < slash))
		return false;

	const std::string ext = scriptPath.substr(dot);

	const std::map<std::string, std::string>& cgi = loc.getCgi();
	std::map<std::string, std::string>::const_iterator it = cgi.find(ext);
	if (it == cgi.end())
		return false;
	interpreter = it->second;
	return true;
}

static void splitScriptPath(const std::string& scriptPath, std::string& dir, std::string& file)
{
	size_t lastSlash = scriptPath.find_last_of('/');
	if (lastSlash == std::string::npos)
	{
		dir.clear();
		file = scriptPath;
	}
	else if (lastSlash == 0)
	{
		dir = "/";
		file = scriptPath.substr(1);
	}
	else
	{
		dir = scriptPath.substr(0, lastSlash);
		file = scriptPath.substr(lastSlash + 1);
	}
}

static bool parseCgiStatus(const std::string& value, int& outStatus)
{
	if (value.size() < 3)
		return false;
	if (!std::isdigit(static_cast<unsigned char>(value[0]))
		|| !std::isdigit(static_cast<unsigned char>(value[1]))
		|| !std::isdigit(static_cast<unsigned char>(value[2])))
		return false;
	if (value.size() > 3 && value[3] != ' ' && value[3] != '\t')
		return false;
	int code = (value[0] - '0') * 100 + (value[1] - '0') * 10 + (value[2] - '0');
	if (code < 100 || code > 599)
		return false;
	outStatus = code;
	return true;
}

static std::string statusReason(int code)
{
	switch (code)
	{
		case 200: return "OK";
		case 201: return "Created";
		case 204: return "No Content";
		case 301: return "Moved Permanently";
		case 302: return "Found";
		case 303: return "See Other";
		case 304: return "Not Modified";
		case 307: return "Temporary Redirect";
		case 308: return "Permanent Redirect";
		case 400: return "Bad Request";
		case 403: return "Forbidden";
		case 404: return "Not Found";
		case 405: return "Method Not Allowed";
		case 413: return "Payload Too Large";
		case 500: return "Internal Server Error";
		case 502: return "Bad Gateway";
		case 503: return "Service Unavailable";
		case 504: return "Gateway Timeout";
		default:  return "Status";
	}
}

static std::string toString(size_t n)
{
	std::ostringstream oss;
	oss << n;
	return oss.str();
}