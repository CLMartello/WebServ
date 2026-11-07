/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   NetworkManage.cpp                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: frnicola <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 17:44:00 by frnicola          #+#    #+#             */
/*   Updated: 2026/10/31 17:44:03 by frnicola         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "./Network/NetworkManage.hpp"

NetworkManage::NetworkManage() : _serverConfig()
{};

NetworkManage::NetworkManage(std::vector<ServerConfig> serverConfig): _serverConfig(serverConfig) 
{};

NetworkManage& NetworkManage::operator=(const NetworkManage& other)
{
	if (this != &other)
	{
		_listeningSockets = other._listeningSockets;
		_serverConfig = other._serverConfig;
	}
	return (*this);
}

NetworkManage::~NetworkManage()
{};

void NetworkManage::initialize()
{
	// config for config
	for (std::size_t i = 0; i < _serverConfig.size(); i++)
	{
		// interface for interface
		for (std::size_t x = 0; x < _serverConfig[i].getInterface().size(); x++)
		{
			ListeningSocket socket = ListeningSocket(_serverConfig[i].getInterface()[x]);

			// init Socket with ip and port
			socket.initialize();
			socket.setServerConfig(_serverConfig[i]);
			_listeningSockets.push_back(socket);
		}
	}
}

std::vector<ListeningSocket> NetworkManage::getSockets()
{
	return (_listeningSockets);
}
