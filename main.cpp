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
		std::cout << "***** TEST 1 *****" << std::endl;
		const std::string raw = "Content-Type: text/html\n<h1>Hi</h1>";
		FileResult res = parseCgiOutput(raw);
		std::cout << "Status:" << res.status << std::endl;
		std::cout << "contentType:" << res.contentType << std::endl;
		std::cout << "location:" << res.location << std::endl;
		std::cout << "body:" << res.body << std::endl;
		std::cout << std::endl;
	}

	{
		std::cout << "***** TEST 2 *****" << std::endl;
		LocationConfig loc;
		loc.addCgi(".py", "/usr/bin/python3");

		CgiRequest req;
		req.headers["host"] = "x.com";
		req.headers["content-type"] = "text/plain";
		req.headers["x-my-header"]= "1";
		req.method = "GET";
		req.scriptName = "/cgi-bin/hello.py";
		req.scriptPath = "www/cgi-bin/hello.py";
		req.query = "a=1";
		req.body = "hi there";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		FileResult res = runCgi(loc, req);

		std::cout << "Status: " << res.status <<
		"\nBody: " << res.body <<
		"\ncontentType: " << res.contentType <<
		"\nlocation: " << res.location <<
		std::endl;
	}

	return 0;
}