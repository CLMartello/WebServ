
#ifndef EVENTLOOP_HPP
#define EVENTLOOP_HPP

#include "configuration_tokenizer/includes/ServerConfig.hpp"
#include "Network/NetworkManage.hpp"
#include "EventLoop/ClientRequest.hpp"
#include "HTTP/Parser.hpp"
#include <unistd.h>
#include <poll.h>
#include <vector>

class ElentLoop
{
	private:
		std::vector<ServerConfig>		_config;
		std::vector<ClientRequest> 		_clientsRequest;
		std::vector<pollfd> 			_fdsPoll;
		NetworkManage					_network;

		
	public:
		ElentLoop();
		ElentLoop(std::vector<ServerConfig> config, NetworkManage network);
		ElentLoop& operator=(const ElentLoop& other);
		~ElentLoop();

		//helpers
		void	acceptConnectionWithPoll(int serverFd);
		void 	readClientWithPoll(int clientFd);

		void			acceptPoll();
		void			createPoll();
		ssize_t			accionForRead(int clientFd);
		ClientRequest&	getClient(int id);
};

#endif
