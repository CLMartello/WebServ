/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   EventLoop.cpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: frnicola <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 17:44:00 by frnicola          #+#    #+#             */
/*   Updated: 2026/10/31 17:44:03 by frnicola         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "EventLoop/EventLoop.hpp"

ElentLoop::ElentLoop()
{};

ElentLoop::ElentLoop(std::vector<ServerConfig> config, NetworkManage network) 
	: _config(config), _network(network)
{};

ElentLoop& ElentLoop::operator=(const ElentLoop& other)
{
	if (this != &other)
	{
		_config = other._config;
		_network = other._network;
	}
	return (*this);
}

ElentLoop::~ElentLoop()
{};


// ---- Sequential ----


void ElentLoop::acceptSequential()
{
	while (true)
	{
		for (std::size_t i = 0; i < this->_network.getSockets().size(); i++)
		{
			// I take the socket
			this->_network.getSockets()[i].printAddres();
			int serverFd = this->_network.getSockets()[i].getFd();

			// Waiting for connections
			std::cout << "Waiting for connections..." << std::endl << std::endl ;
			acceptConnection(serverFd);
		}
	}
}

void ElentLoop::acceptConnection(int serverFd)
{
	int clientFd = accept(serverFd, NULL, NULL);
	if (clientFd == -1)
		throw std::runtime_error("Error accept");

	// Read sent client
	std::cout << "->We move on FD: " << clientFd << std::endl;
	std::cout << "->Read:" << std::endl << std::endl;
	readClient(clientFd);
};

void ElentLoop::readClient(int clientFd)
{
	char buffer[4096];
	ssize_t bytes = recv(clientFd, buffer, sizeof(buffer), 0);

	if (bytes > 0)
	{
		std::cout.write(buffer, bytes);
		std::cout << std::endl;
	}

	close(clientFd);
}


// ---- With Poll ----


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
