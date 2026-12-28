#ifndef CGI_HPP
#define CGI_HPP

#include <string>
#include <map>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../FileSystem/FileSysInterface.hpp"

static const int CGI_TIMEOUT = 5;

struct CgiRequest
{
	std::map<
		std::string,
		std::string>	headers;
	std::string			method;
	std::string			scriptName;
	std::string			scriptPath;
	std::string			pathInfo;
	std::string			query;
	std::string			body;
	std::string			remoteAddr;
	std::string			serverName;
	int					serverPort;
	//int					clientFd;
};

class Cgi
{
public:
	Cgi(const LocationConfig& loc, const CgiRequest& req, int clientFd);
	~Cgi();

	void				start();
	int					getReadFd() const;
	int					getWriteFd() const;
	void				onReadable();
	void				onWritable();
	void				onInputClosed();
	void				onOutputClosed();
	bool				isDone() const;
	bool				hasTimedOut(time_t now) const;
	bool				tryFinish(time_t now);
	void				abort();
	std::string			response() const;
	const FileResult&	getResult() const;
	int					getClientFd() const;

private:
	LocationConfig		_loc;
	CgiRequest			_req;
	int					_clientFd;
	int					_inFd;
	int					_outFd;
	pid_t				_pid;
	size_t				_inputOffset;
	std::string			_output;
	time_t				_start;
	bool				_done;
	bool				_eofReached;
	bool				_timedOut;
	bool				_childReaped;
	bool				_childFailed;
	FileResult			_result;

	void				closeInFd();
	void				closeOutFd();
	void				reapChild(bool blocking);
	void				finalizeIfReady();

	Cgi(const Cgi&);
	Cgi& operator=(const Cgi&);
};

std::vector<std::string>	buildEnv(const CgiRequest& req);
std::vector<char*>			toEnvp(std::vector<std::string>& env);

FileResult					parseCgiOutput(const std::string& raw);
#endif