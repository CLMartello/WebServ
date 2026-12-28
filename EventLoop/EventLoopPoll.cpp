#include "EventLoop/EventLoop.hpp"

void EventLoop::createPoll()
{
	std::vector<ListeningSocket> sockets = _network.getSockets();

	for (size_t i = 0; i < sockets.size(); i++)
	{
		addPollFd(sockets[i].getFd(), POLLIN);
		sockets[i].printAddres();
	}
}

// Single poll() for every fd: listening sockets, clients and CGI pipes.
// A finite timeout lets checkTimeouts() run even when nothing happens.
void EventLoop::acceptPoll()
{
	createPoll();
	std::cout << GREEN << "\nWaiting for connections...\n" << RESET;
	while (true)
	{
		int timeout = _cgiClients.empty() ? POLL_TIMEOUT_MS : POLL_TIMEOUT_CGI_MS;
		int ready = poll(&_fdsPoll[0], _fdsPoll.size(), timeout);

		if (ready > 0)
			processEvents();
		checkTimeouts();
	}
}

// Snapshot the ready fds first: handling an event can add or remove
// entries in _fdsPoll, so we never iterate the live vector.
void EventLoop::processEvents()
{
	std::vector<pollfd> ready;

	_staleFds.clear();
	for (size_t i = 0; i < _fdsPoll.size(); i++)
	{
		if (_fdsPoll[i].revents != 0)
			ready.push_back(_fdsPoll[i]);
	}
	for (size_t i = 0; i < ready.size(); i++)
		dispatchEvent(ready[i].fd, ready[i].revents);
}

void EventLoop::dispatchEvent(int fd, short revents)
{
	if (_staleFds.count(fd))
		return;
	if (_network.getSocket(fd) != NULL)
	{
		if (revents & POLLIN)
			acceptConnectionWithPoll(fd);
	}
	else if (_cgiFdToClient.count(fd))
		handleCgiEvent(fd, revents);
	else if (_clientsRequest.count(fd))
		handleClientEvent(fd, revents);
}

void EventLoop::acceptConnectionWithPoll(int serverFd)
{
	const ListeningSocket* listener = _network.getSocket(serverFd);
	int clientFd = accept(serverFd, NULL, NULL);

	if (clientFd == -1)
		return;
	if (fcntl(clientFd, F_SETFL, O_NONBLOCK) == -1)
	{
		close(clientFd);
		return;
	}
	ClientRequest client(clientFd);
	client.setServerConfig(listener->getServerConfig());
	client.getPullFd().fd = clientFd;
	client.getPullFd().events = POLLIN;
	client.getPullFd().revents = 0;
	_clientsRequest[clientFd] = client;
	addPollFd(clientFd, POLLIN);
	_lastActivity[clientFd] = time(NULL);
	std::cout << YELLOW << "[EventLoop] NEW client! FD: " << clientFd << "\n" << RESET;
}
