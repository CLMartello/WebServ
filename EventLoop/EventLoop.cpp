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

void ElentLoop::accept_sequential()
{
	while (true)
	{
		for (std::size_t i = 0; i < this->_network.getSockets().size(); i++)
		{
			// I take the socket
			this->_network.getSockets()[i].printAddres();
			int serverFd = this->_network.getSockets()[i].getFd();

			// Waiting for connections
			std::cout << "Waiting for connections..." << std::endl;
			int clientFd = accept(serverFd, NULL, NULL);

			if (clientFd == -1)
				throw std::runtime_error("Error accept");

			// Read sent client
			std::cout << "New Client!" << std::endl;
			char buffer[4096];

			ssize_t bytes = recv(clientFd, buffer, sizeof(buffer), 0);

			if (bytes > 0)
			{
				std::cout << "Read:" << std::endl;
				std::cout.write(buffer, bytes);
				std::cout << std::endl;
			}

			close(clientFd);
		}
	}
}