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

ElentLoop::ElentLoop(){}

ElentLoop::ElentLoop(ServerConfig _config, NetworkManage _network)
	: config(_config), network(_network)
{}

void ElentLoop::accept_sequential()
{
	while (true)
	{
		for(int i = 0; i < this->config.CantServers; i++)
		{
			// espero el acept
			this->network.getSocket(i).printAddres();
			int serverFd = this->network.getSocket(i).getFd();

			// Esperar una conexión
			std::cout << "Waiting for connections..." << std::endl;
			int clientFd = accept(serverFd, NULL, NULL);

			if (clientFd == -1)
				throw std::runtime_error("Error accept");

			std::cout << "New Client!" << std::endl;

			// Read sent client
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