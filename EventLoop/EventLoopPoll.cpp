
#include "EventLoop/EventLoop.hpp"

void ElentLoop::createPoll()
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

void ElentLoop::acceptPoll()
{
	// create poll fileDescriptors
	createPoll();
	size_t serversCount = _fdsPoll.size();
	
	while (true)
    {
		// Read Poll
		std::cout << "Waiting for connections..." << std::endl << std::endl ;
        int ready = poll(&_fdsPoll[0], _fdsPoll.size(), -1);
        if (ready == -1)
            throw std::runtime_error("Poll error");

		for (size_t i=0; i < _fdsPoll.size(); i++)
        {
            if (_fdsPoll[i].revents & POLLIN)
            {
                std::cout << "->Activity in FD: " << _fdsPoll[i].fd << std::endl;
				if (i < serversCount)
                	acceptConnectionWithPoll(_fdsPoll[i].fd);
				else
            		readClientWithPoll(_fdsPoll[i].fd);
            }
            else if (i >= serversCount
            	&& (_fdsPoll[i].revents & (POLLERR | POLLHUP | POLLNVAL)))
            {
            	close(_fdsPoll[i].fd);
            	_fdsPoll.erase(_fdsPoll.begin() + i);
            	i--;
            }
        }
	}
}

void ElentLoop::acceptConnectionWithPoll(int serverFd)
{
    int clientFd = accept(serverFd, NULL, NULL);
	if (clientFd == -1)
		throw std::runtime_error("Error accept");
	
	// FD not blocking
	int flags = fcntl(clientFd, F_GETFL, 0);
	if (flags == -1 || fcntl(clientFd, F_SETFL, flags | O_NONBLOCK) == -1)
	{
    	close(clientFd);
    	throw std::runtime_error("Error setting client non-blocking");
	}

    pollfd client;

    client.fd = clientFd;
    client.events = POLLIN;
    client.revents = 0;

    _fdsPoll.push_back(client);

    std::cout << "->NEW client! FD: " << clientFd << std::endl;
}

void ElentLoop::readClientWithPoll(int clientFd)
{
    char buffer[4096];

    ssize_t bytes = recv(clientFd, buffer, sizeof(buffer), 0);

    if (bytes > 0)
    {
        std::cout << "Client FD: " << clientFd << std::endl;
        std::cout.write(buffer, bytes);
        std::cout << std::endl;
    }
    else if (bytes == 0)
    {
        std::cout << "Client disconnected: " << clientFd << std::endl;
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
    else if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
    {
        throw std::runtime_error("Error reading client");
    }
}
