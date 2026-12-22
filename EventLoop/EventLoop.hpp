
#ifndef EVENTLOOP_HPP
#define EVENTLOOP_HPP

#include "Server_Configuration/includes/ServerConfig.hpp"
#include "Network/NetworkManage.hpp"
#include "EventLoop/ClientRequest.hpp"
#include "HTTP/Parser.hpp"
#include <map>
#include <unistd.h>
#include <poll.h>
#include <vector>

#define RED "\033[1;31m"
#define GREEN  "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE  "\033[1;34m"
#define RESET  "\033[0m"


class EventLoop
{
	private:
		std::vector<ServerConfig>		_config;
		std::map<int, ClientRequest> 	_clientsRequest;
		std::vector<pollfd> 			_fdsPoll;
		NetworkManage					_network;
		std::map<int, int>				_cgiFdToClient;
		
	public:
		EventLoop();
		EventLoop(std::vector<ServerConfig> config, NetworkManage network);
		EventLoop& operator=(const EventLoop& other);
		~EventLoop();

		//helpers
		void	acceptConnectionWithPoll(int serverFd);
		void 	readClientWithPoll(int clientFd);

		void			acceptPoll();
		void			createPoll();
		void			closeClientFd(int clientFd);
		ssize_t			accionForRead(int clientFd);
		bool			sendWithPoll(int clientFd, const std::string* response = NULL);
		ClientRequest&	getClient(int id);
		pollfd&			getFdPoll(int clientFd);

		void			registerCgiFds(int clientFd);
		void			handleCgiEvent(int cgiFd, short events);
		void			updateCgi(int clientFd);
		void			removeCgiFds(int clientFd);
};

#endif
