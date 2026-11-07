/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ListeningSocket.cpp		                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: frnicola <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 17:44:00 by frnicola          #+#    #+#             */
/*   Updated: 2026/10/31 17:44:03 by frnicola         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <sys/socket.h>
#include <netinet/in.h>
#include <cstring>
#include <stdexcept>
#include <sys/socket.h>
#include <cerrno>
#include <string>
#include <arpa/inet.h>
#include "ListeningSocket.hpp"

ListeningSocket::ListeningSocket()
    : fd(-1), config()
{}

ListeningSocket::ListeningSocket(const Config& config)
    : fd(-1), config(config)
{}

int	ListeningSocket::getFd() const
{
	return (this->fd);
}

void ListeningSocket::printAddres()
{
    char ip[INET_ADDRSTRLEN];

    inet_ntop(AF_INET, &this->addr.sin_addr, ip, sizeof(ip));

    std::cout << "curl http://" << ip << ":"
              << ntohs(this->addr.sin_port)
              << "/" << std::endl;
}

void ListeningSocket::initialize()
{
	// Create only socket
    this->fd = socket(AF_INET, SOCK_STREAM, 0);
    if (this->fd == -1)
		throw std::runtime_error("Error creating socket");

	// Permitir reutilizar la dirección
	int opt = 1;
	if (setsockopt(this->fd, SOL_SOCKET, SO_REUSEADDR,	&opt, sizeof(opt)) == -1)
		throw std::runtime_error("Error setting SO_REUSEADDR");

	// guardamos memoria para almacenar xxx.xxx.xxx.xxx una ip y la colcoamos en 0
	memset(&addr, 0, sizeof(this->addr));

	// confguramos la ip:port
	this->addr.sin_family = AF_INET;
	this->addr.sin_port = htons(config.port);

	if (inet_pton(AF_INET, config.host.c_str(), &this->addr.sin_addr) != 1)
    	throw std::runtime_error("Invalid IP address");

	// Asociar el socket a la IP y puerto
	if (bind(this->fd, (sockaddr*)&this->addr, sizeof(this->addr)) == -1)
		throw std::runtime_error(std::string("Error binding socket: ") + std::strerror(errno));

	// Colocar el socket a la escucha
	if (listen(this->fd, SOMAXCONN) == -1)
		throw std::runtime_error("Error listening socket");

}
