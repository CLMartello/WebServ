#include <vector>
#include "Server_Configuration/includes/Configuration.hpp"
#include "Network/NetworkManage.hpp"
#include "EventLoop/EventLoop.hpp"
#include "FileSystem/FileSysInterface.hpp"

int main(int argc, char** argv)
{
	if (argc != 2)
	{
 		std::cerr << "\033[1;31mError:\033[0m Usage: ./WebServer config_files/<configuration_file>" << std::endl;
 		return 1;
 	}

	// Parsing ade
	std::vector<ServerConfig>	Servers;
	Servers = getAllServers(argv[1]);

	// Network socket, puertos and ip for all servers
	NetworkManage Network = NetworkManage(Servers);
	Network.initialize();

	// Elevenlopp acept and response
	ElentLoop event = ElentLoop(Servers, Network);
	event.acceptPoll();
}