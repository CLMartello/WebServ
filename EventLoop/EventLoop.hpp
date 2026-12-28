#ifndef EVENTLOOP_HPP
#define EVENTLOOP_HPP

#include "Server_Configuration/includes/ServerConfig.hpp"
#include "Network/NetworkManage.hpp"
#include "EventLoop/ClientRequest.hpp"
#include "HTTP/Parser.hpp"
#include <map>
#include <set>
#include <ctime>
#include <unistd.h>
#include <poll.h>
#include <vector>

#define RED "\033[1;31m"
#define GREEN  "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE  "\033[1;34m"
#define RESET  "\033[0m"

static const int	CLIENT_TIMEOUT = 30;		// seconds of inactivity before 408
static const int	POLL_TIMEOUT_MS = 1000;		// poll wake-up to check timeouts
static const int	POLL_TIMEOUT_CGI_MS = 50;	// faster wake-up while a CGI runs

class EventLoop
{
	private:
		std::vector<ServerConfig>		_config;
		std::map<int, ClientRequest> 	_clientsRequest;
		std::vector<pollfd> 			_fdsPoll;
		NetworkManage					_network;
		std::map<int, int>				_cgiFdToClient;	// CGI pipe fd -> client fd
		std::set<int>					_cgiClients;	// clients with a running CGI
		std::set<int>					_staleFds;		// fds removed during this poll round
		std::map<int, time_t>			_lastActivity;	// client fd -> last I/O time

	public:
		EventLoop();
		EventLoop(std::vector<ServerConfig> config, NetworkManage network);
		EventLoop& operator=(const EventLoop& other);
		~EventLoop();

		ClientRequest&	getClient(int id);

		// EventLoopPoll.cpp
		void			acceptPoll();
		void			createPoll();
		void			processEvents();
		void			dispatchEvent(int fd, short revents);
		void			acceptConnectionWithPoll(int serverFd);

		// EventLoopIO.cpp
		void			handleClientEvent(int clientFd, short revents);
		void 			readClientWithPoll(int clientFd);
		ssize_t			accionForRead(int clientFd);
		bool			feedParser(int clientFd, const char* data, size_t size);

		// EventLoopSend.cpp
		void			queueResponse(int clientFd, const std::string& response, bool closeAfter);
		bool			sendWithPoll(int clientFd);
		void			startNextRequest(int clientFd);

		// EventLoopFds.cpp
		void			addPollFd(int fd, short events);
		void			removePollFd(int fd);
		void			setClientEvents(int clientFd, short events);
		void			closeClientFd(int clientFd);

		// EventLoopCgi.cpp
		void			registerCgiFds(int clientFd);
		void			handleCgiEvent(int cgiFd, short revents);
		void			updateCgi(int clientFd);
		void			removeCgiFds(int clientFd, bool onlyClosed);
		void			finishCgi(int clientFd);

		// EventLoopTimeout.cpp
		void			checkTimeouts();
		void			checkCgiTimeouts(time_t now);
		void			checkClientTimeouts(time_t now);
		void			sendTimeoutResponse(int clientFd);
};

#endif
