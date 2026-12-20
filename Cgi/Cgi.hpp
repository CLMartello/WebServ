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
	Cgi(const LocationConfig& loc, const CgiRequest& req);
	~Cgi();

	void	start();

	bool	isDone()const;
	int		getReadFd()const;
	int		getWriteFd()const;

	void	onReadable();
	void	onWriteable();
	void	abort();
	bool	hasTimedOut(time_t now)const;

	FileResult	result()const;

private:
	Cgi(const Cgi&);
	Cgi& operator=(const Cgi&);
};

std::vector<std::string> buildEnv(const CgiRequest& req);
std::vector<char*> toEnvp(std::vector<std::string>& env);

FileResult runCgi(const LocationConfig& loc, const CgiRequest& req);
FileResult parseCgiOutput(const std::string& raw);
//int checkScript(const LocationConfig& loc, const std::string& scriptPath, std::string& interpreter);
#endif