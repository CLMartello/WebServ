#include <vector>
#include "Server_Configuration/includes/Configuration.hpp"
#include "Network/NetworkManage.hpp"
#include "EventLoop/EventLoop.hpp"
#include "FileSystem/FileSysInterface.hpp"

// Used when the server is started without arguments.
#define DEFAULT_CONFIG "config_files/standard.config"

int main(int argc, char** argv)
{
	if (argc > 2)
	{
 		std::cerr << "\033[1;31mError:\033[0m Usage: ./WebServer [config_files/<configuration_file>]" << std::endl;
 		return (1);
 	}
	const char* configPath = (argc == 2) ? argv[1] : DEFAULT_CONFIG;

	try
	{
		std::vector<ServerConfig>	Servers = getAllServers(configPath);

		// Network socket, puertos and ip for all servers
		NetworkManage Network = NetworkManage(Servers);
		Network.initialize();

		// Elevenlopp acept and response
		EventLoop event = EventLoop(Servers, Network);
		event.acceptPoll();

		return (0);
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		return (1);
	}
}