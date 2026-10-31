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

#include "NetworkManage.hpp"

NetworkManage::NetworkManage(ServerConfig serverConfig)
    : serverConfig(serverConfig)
{}

void NetworkManage::initialize()
{
	for(int i = 0; i < serverConfig.CantServers; i++)
	{
		ListeningSocket socket = ListeningSocket(serverConfig.configs[i]);

		// Inicar el socket

		// Ver el puerto

		// Asociar socket con puerto

		// Si todo esta bien, devuelvo un OK.

	}
}

