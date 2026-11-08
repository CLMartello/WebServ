
#ifndef EVENTLOOP_HPP
#define EVENTLOOP_HPP

#include "configuration_tokenizer/includes/ServerConfig.hpp"
#include "Network/NetworkManage.hpp"
#include "HTTP/Parser.hpp"
#include <unistd.h>
#include <poll.h>
#include <map>
#include <vector>

class ElentLoop
{
	private:
		std::vector<ServerConfig>	_config;
		std::vector<pollfd> 		_fdsPoll;
		NetworkManage				_network;
		std::map<int, Parser>		_parsers;
		
	public:
		ElentLoop();
		ElentLoop(std::vector<ServerConfig> config, NetworkManage network);
		ElentLoop& operator=(const ElentLoop& other);
		~ElentLoop();

		//helpers
		void	acceptConnection(int serverFd);
		void	acceptConnectionWithPoll(int serverFd);
		void 	readClient(int clientFd);
		void 	readClientWithPoll(int clientFd);

		void	acceptSequential();
		void	acceptPoll();
		void	createPoll();
		ssize_t	accionForRead(int clientFd);
};

#endif
