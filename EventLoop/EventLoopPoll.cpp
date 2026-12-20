
#include "EventLoop/EventLoop.hpp"

void EventLoop::createPoll()
{
	for (size_t i=0; i < _network.getSockets().size(); i++)
	{
		pollfd tem;

		tem.fd = _network.getSockets()[i].getFd();
		tem.events = POLLIN;
		tem.revents = 0;

		_fdsPoll.push_back(tem);
		_network.getSockets()[i].printAddres();
	}
}

void EventLoop::acceptPoll()
{
	// create poll fileDescriptors
	createPoll();
	size_t serversCount = _fdsPoll.size();
	
	while (true)
    {
		// Read Poll
		std::cout << GREEN << "\nWaiting for connections...\n" << RESET;
        int ready = poll(&_fdsPoll[0], _fdsPoll.size(), -1);
        if (ready == -1)
            throw std::runtime_error("[EventLoop] Poll error");

		for (size_t i=0; i < _fdsPoll.size(); i++)
        {
            if (_fdsPoll[i].revents & POLLIN)
            {
                std::cout << "\n->Activity in FD: " << _fdsPoll[i].fd << std::endl;
				if (i < serversCount)
                	acceptConnectionWithPoll(_fdsPoll[i].fd);
				else
            		readClientWithPoll(_fdsPoll[i].fd);
            }
            else if (i >= serversCount && (_fdsPoll[i].revents & (POLLERR | POLLHUP | POLLNVAL)))
            {
            	close(_fdsPoll[i].fd);
            	_fdsPoll.erase(_fdsPoll.begin() + i);
            	i--;
            }
        }

	}
}

void EventLoop::acceptConnectionWithPoll(int serverFd)
{
	const ListeningSocket* listener = _network.getSocket(serverFd);
	if (listener == NULL)
		throw std::runtime_error("[EventLoop] No listening socket for accepted FD");

    int clientFd = accept(serverFd, NULL, NULL);
	if (clientFd == -1)
		throw std::runtime_error("[EventLoop] Error accept");
	
	// FD not blocking
	int flags = fcntl(clientFd, F_GETFL, 0);
	if (flags == -1 || fcntl(clientFd, F_SETFL, flags | O_NONBLOCK) == -1)
	{
    	close(clientFd);
    	throw std::runtime_error("[EventLoop] Error setting client non-blocking");
	}

	ClientRequest client(clientFd);
	client.setServerConfig(listener->getServerConfig());
	client.getPullFd().fd = clientFd;
    client.getPullFd().events = POLLIN;
    client.getPullFd().revents = 0;

    _fdsPoll.push_back(client.getPullFd());
	_clientsRequest.push_back(client);

    std::cout << YELLOW << "[EventLoop] NEW client! FD: " << clientFd << "\n" << RESET;
}

void EventLoop::readClientWithPoll(int clientFd)
{
	ssize_t bytes = accionForRead(clientFd);

	// case Errors
    if (bytes == 0)
    {
        std::cout << YELLOW << "[EventLoop] Client disconnected: " << clientFd << "\n" << RESET;
        close(clientFd);

        // Eliminar este FD de _fdsPoll
        for (size_t i = 0; i < _fdsPoll.size(); i++)
        {
            if (_fdsPoll[i].fd == clientFd)
            {
                _fdsPoll.erase(_fdsPoll.begin() + i);
                break;
            }
        }
    }
    else if (bytes == -1 && errno != EAGAIN && errno != EWOULDBLOCK	&& errno != EINTR)
    {
        throw std::runtime_error("[EventLoop] Error reading client");
    }
}
