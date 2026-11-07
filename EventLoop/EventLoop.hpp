/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   EventLoop.hpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: frnicola <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 17:44:00 by frnicola          #+#    #+#             */
/*   Updated: 2026/10/31 17:44:03 by frnicola         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef EVENTLOOP_HPP
#define EVENTLOOP_HPP

#include "ServerConfig.hpp"
#include "Network/NetworkManage.hpp"
#include <unistd.h>

class ElentLoop
{
	private:
		ServerConfig config;
		NetworkManage network;
	
	public:
		ElentLoop();
		ElentLoop(ServerConfig _config, NetworkManage _network);

		void accept_sequential();
};

#endif