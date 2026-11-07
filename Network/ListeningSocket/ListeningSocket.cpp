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

#include "ListeningSocket.hpp"

ListeningSocket::ListeningSocket() : _config(), _fd(-1)
{
	memset(&this->_addr, 0, sizeof(this->_addr));
};

ListeningSocket::ListeningSocket(const _interfaceStruct& config) : _config(config), _fd(-1)
{
	memset(&this->_addr, 0, sizeof(this->_addr));
};

ListeningSocket& ListeningSocket::operator=(const ListeningSocket& other)
{
	if (this != &other)
	{
		_config = other._config;
		_serverConfig = other._serverConfig;
		_addr = other._addr;
		_fd = other._fd;
	}
	return (*this);
}

ListeningSocket::~ListeningSocket()
{};


void ListeningSocket::initialize()
{
	// Create only socket
    this->_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (this->_fd == -1)
		throw std::runtime_error("[ListeningSocket] Error creating socket");

	// Permitir reutilizar la dirección
	int opt = 1;
	if (setsockopt(this->_fd, SOL_SOCKET, SO_REUSEADDR,	&opt, sizeof(opt)) == -1)
		throw std::runtime_error("[ListeningSocket] Error setting SO_REUSEADDR");

	// Socket not blocking
	int flags = fcntl(this->_fd, F_GETFL, 0);
	if (flags == -1 || fcntl(this->_fd, F_SETFL, flags | O_NONBLOCK) == -1)
		throw std::runtime_error("[ListeningSocket] Error setting non-blocking");
		
	// confguramos la ip:port
	this->_addr.sin_family = AF_INET;
	this->_addr.sin_port = htons(_config._port);

	if (inet_pton(AF_INET, _config._host.c_str(), &this->_addr.sin_addr) != 1)
    	throw std::runtime_error("[ListeningSocket] Invalid IP address");

	// Asociar el socket a la IP y puerto
	if (bind(this->_fd, (sockaddr*)&this->_addr, sizeof(this->_addr)) == -1)
		throw std::runtime_error(std::string("[ListeningSocket] Error binding socket: ") + std::strerror(errno));

	// Colocar el socket a la escucha
	if (listen(this->_fd, SOMAXCONN) == -1)
		throw std::runtime_error("[ListeningSocket] Error listening socket");
}


int	ListeningSocket::getFd() const
{
	return (this->_fd);
}

void	ListeningSocket::setServerConfig(ServerConfig config)
{
	_serverConfig = config;
};

ServerConfig	ListeningSocket::getServerConfig()
{
	return (_serverConfig);
};

void ListeningSocket::printAddres()
{
    char ip[INET_ADDRSTRLEN];

    inet_ntop(AF_INET, &this->_addr.sin_addr, ip, sizeof(ip));

    std::cout << "ServerName: " << this->getServerConfig().getName()
			<< " | curl http://" << ip << ":"
			<< ntohs(this->_addr.sin_port)
            << "/" << std::endl;
}
