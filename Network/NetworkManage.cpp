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

#include <stdexcept>
#include "./Network/NetworkManage.hpp"

NetworkManage::NetworkManage()
    : serverConfig()
{}

NetworkManage::NetworkManage(ServerConfig serverConfig)
    : serverConfig(serverConfig)
{}

void NetworkManage::initialize()
{
	for(int i = 0; i < serverConfig.CantServers; i++)
	{
		listeningSockets.push_back(ListeningSocket(serverConfig.configs[i]));

		// init Socket with ip, and port
		listeningSockets[i].initialize();
	}
}

ListeningSocket NetworkManage::getSocket(int pos)
{
	if (pos >= serverConfig.CantServers)
		throw std::runtime_error("There is no such thing as a size");

	return(listeningSockets[pos]);
}
