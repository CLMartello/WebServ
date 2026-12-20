#include <vector>
#include "Server_Configuration/includes/Configuration.hpp"
#include "Network/NetworkManage.hpp"
#include "EventLoop/EventLoop.hpp"
#include "FileSystem/FileSysInterface.hpp"
#include "Cgi/Cgi.hpp"
#include <sys/wait.h>
#include <unistd.h>

// int main(int argc, char** argv)
// {
// 	if (argc != 2)
// 	{
//  		std::cerr << "\033[1;31mError:\033[0m Usage: ./WebServer config_files/<configuration_file>" << std::endl;
//  		return 1;
//  	}

// 	// Parsing ade
// 	std::vector<ServerConfig>	Servers;
// 	Servers = getAllServers(argv[1]);

// 	// Network socket, puertos and ip for all servers
// 	NetworkManage Network = NetworkManage(Servers);
// 	Network.initialize();

// 	// Elevenlopp acept and response
// 	ElentLoop event = ElentLoop(Servers, Network);
// 	event.acceptPoll();
// }

int main(int argc, char* argv[])
{
	(void)argc;
	(void)argv;

	{
		const std::string raw = "Content-Type: text/html\n<h1>Hi</h1>";
		FileResult res = parseCgiOutput(raw);
		std::cout << "Status:" << res.status << std::endl;
		std::cout << "contentType:" << res.contentType << std::endl;
		std::cout << "location:" << res.location << std::endl;
		std::cout << "body:" << res.body << std::endl;
		std::cout << std::endl;
	}
	
	int 	inPipe[2], outPipe[2];
	if (pipe(inPipe) != 0 || pipe(outPipe) != 0)
	{
		std::cerr << "Couldn't pipe" << std::endl;
		return 1;
	}

	char* const pyargs[] = {const_cast<char *>("python3"),
							const_cast<char *>("www/cgi-bin/hello.py"),
							NULL};

	CgiRequest req;
	req.headers["host"] = "x.com";
	req.headers["content-type"] = "text/plain";
	req.headers["x-my-header"]= "1";

	req.method = "POST";
	req.scriptName = "/cgi-bin/hello.py";
	req.scriptPath = "www/cgi-bin/hello.py";
	req.query = "a=1";
	req.body = "hello\nthere";
	req.remoteAddr = "127.0.0.1";
	req.serverName = "main.local";
	req.serverPort = 8080;

	std::vector<std::string> myenv = buildEnv(req);
	std::vector<char*> envp = toEnvp(myenv);

	pid_t	pid = fork();
	if (pid < 0)
	{
		close(inPipe[0]);
		close(inPipe[1]);
		close(outPipe[0]);
		close(outPipe[1]);
		std::cerr << "Couldn't fork" << std::endl;
		return 2;
	}

	if (pid == 0)
	{
		if (dup2(inPipe[0], 0) < 0 || dup2(outPipe[1], 1) < 0)
		{
			close(inPipe[0]); close(inPipe[1]);
			close(outPipe[0]); close(outPipe[1]);
			std::cerr << "dup2 failed" << std::endl;
			_exit(EXIT_FAILURE);
		}
		close(inPipe[0]); close(inPipe[1]);
		close(outPipe[0]); close(outPipe[1]);
		execve("/usr/bin/python3", pyargs, &envp[0]);
		close(inPipe[1]);
		std::cerr << "execve failed" << std::endl;
		_exit(127);
	}

	if (pid != 0)
	{
		close(inPipe[0]);
		close(outPipe[1]);

		if (!req.body.empty())
			write(inPipe[1], req.body.data(), req.body.size());
		close(inPipe[1]);

		std::string output;
		char buf[4096];
		ssize_t n;
		while ((n = read(outPipe[0], buf, sizeof(buf))) > 0)
			output.append(buf, n);
		close(outPipe[0]);

		int wstatus = 0;
		waitpid(pid, &wstatus, 0);
		if (WIFEXITED(wstatus) && WEXITSTATUS(wstatus) != 0)
			std::cout << "Child exited with code " << WEXITSTATUS(wstatus) << std::endl;
		else
			std::cout << "------- script output ---------\n" << output;
	}

	return 0;
}