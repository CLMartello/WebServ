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

#include "ServerConfig.hpp"
#include "Network/NetworkManage.hpp"
#include "EventLoop/EventLoop.hpp"

int	main()
{
	// Parsing ade
	ServerConfig conf = ServerConfig();
	conf.CantServers = 3;

	Config config;
	config.host = "0.0.0.0";
	config.port = 6000;

	Config config1;
	config1.host = "0.0.0.0";
	config1.port = 7000;

	Config config2;
	config2.host = "0.0.0.0";
	config2.port = 8000;
	
	conf.configs.push_back(config);
	conf.configs.push_back(config1);
	conf.configs.push_back(config2);


	// Network socket, puertos and ip
	NetworkManage Net = NetworkManage(conf);
	Net.initialize();

	// Elevenlopp acept and response
	ElentLoop event = ElentLoop(conf, Net);
	event.accept_sequential();

}
