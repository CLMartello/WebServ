#ifndef CGI_HPP
#define CGI_HPP

#include <string>
#include <map>
#include <sys/wait.h>
#include <poll.h>
#include <signal.h>
#include <ctime>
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

	void	start();
	int		getReadFd()const;
	void	onReadable();
	bool	isDone()const;
	bool	hasTimedOut(time_t now)const;
	void	abort();
	std::string response()const;
	int getClientFd()const;

private:
	int	_clientFd;
	int _outFd;
	pid_t _pid;
	std::string _output;
	time_t _start;
	bool _done;
	FileResult _result;

	Cgi(const Cgi&);
	Cgi& operator=(const Cgi&);
};

std::vector<std::string> buildEnv(const CgiRequest& req);
std::vector<char*> toEnvp(std::vector<std::string>& env);

FileResult runCgi(const LocationConfig& loc, const CgiRequest& req);
FileResult parseCgiOutput(const std::string& raw);
#endif