#include <vector>
#include "Server_Configuration/includes/Configuration.hpp"
//#include "Network/NetworkManage.hpp"
//#include "EventLoop/EventLoop.hpp"
#include "FileSystem/FileSystem.hpp"

// int	main()
// {
// 	// Parsing ade
// 	std::vector<ServerConfig>	Servers;

// 		// Server 1
// 		ServerConfig conf1 = ServerConfig();
// 		conf1.setName("Server 1");
// 		conf1.addInterface("0.0.0.0", 6500);
// 		conf1.addInterface("0.0.0.0", 6501);
// 		conf1.addInterface("0.0.0.0", 6502);
// 		Servers.push_back(conf1);

// 		// Server 2
// 		ServerConfig conf2 = ServerConfig();
// 		conf2.setName("Server 2");
// 		conf2.addInterface("0.0.0.0", 7500);
// 		Servers.push_back(conf2);

// 	// Network socket, puertos and ip for all servers
// 	NetworkManage Network = NetworkManage(Servers);
// 	Network.initialize();

// 	// Elevenlopp acept and response
// 	ElentLoop event = ElentLoop(Servers, Network);
// 	//event.acceptSequential();
// 	event.acceptPoll();
// }

int main(int argc, char** argv)
{
	if (argc != 2)
	{
		std::cerr << "\033[1;31mError:\033[0m Usage: ./WebServer config_files/<configuration_file>" << std::endl;
		return 1;
	}

	std::vector<ServerConfig> Servers;
	const LocationConfig* Loc;
	std::string path;
	std::string query;
	const std::string uri[7] = {"www/index.html",
								"/my%20file.txt",
								"/page?x=1",
								"/../../etc/passwd",
								"/%2e%2e/secret",
								"/a%zz",
								"/file%00.txt"};

	const std::string pathTypeTest[] = {"www/index.html",
										"www",
										"www/nope.html",
										"www.index.html/foo",
										"/dev/null",
										"ade_test.txt"};

	try
	{
		Servers = getAllServers(argv[1]);

		for (size_t i = 0; i < Servers.size(); i++)
		{
			for (size_t j = 0; j < 7; j++){
				Loc = Servers[i].findLocation(uri[j]);
				if (!Loc)
					continue;
				std::cout << "URI [" << uri[j] << "]\n\t";
				if (buildPath(Servers[i], *Loc, uri[j], path, query))
					std::cout << "Path: " << path << "\n\tQuery: " << query << std::endl;
				else
					std::cout << "\033[1;31mREJECTED\033[0m" << std::endl;
			}
		}

		std::string pathenum[] = {"PATH_NOT_FOUND", "PATH_FORBIDDEN", "PATH_FILE", "PATH_DIRECTORY", "PATH_OTHER"};
		for (size_t i = 0; i < (sizeof(pathTypeTest)/sizeof(pathTypeTest[0])); i++)
		{
			PathType res = getPathType(pathTypeTest[i]);
			for (size_t j = 0; j < 5; j++)
			{
				if (res == j)
					std::cout << pathTypeTest[i] << ": " << pathenum[res] << std::endl;
			}
		}
	}
	catch (std::exception& e)
	{
		std::cerr << "\033[1;31m Error:\033[0m " << e.what() << std::endl;
		return 2;
	}
	return 0;
}