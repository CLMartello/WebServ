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

#include <vector>
#include "configuration_tokenizer/includes/ServerConfig.hpp"
#include "Network/NetworkManage.hpp"
#include "EventLoop/EventLoop.hpp"

int	main()
{
	// Parsing ade
	std::vector<ServerConfig>	Servers;

		// Server 1
		ServerConfig conf1 = ServerConfig();
		conf1.setName("Server 1");
		conf1.addInterface("0.0.0.0", 6500);
		conf1.addInterface("0.0.0.0", 6501);
		conf1.addInterface("0.0.0.0", 6502);
		Servers.push_back(conf1);

		// Server 2
		ServerConfig conf2 = ServerConfig();
		conf2.setName("Server 2");
		conf2.addInterface("0.0.0.0", 7500);
		Servers.push_back(conf2);

	// Network socket, puertos and ip for all servers
	NetworkManage Network = NetworkManage(Servers);
	Network.initialize();

	// Elevenlopp acept and response
	ElentLoop event = ElentLoop(Servers, Network);
	//event.acceptSequential();
	event.acceptPoll();
}
