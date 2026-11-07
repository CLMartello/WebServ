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

#include "configuration_tokenizer/includes/ServerConfig.hpp"
#include "Network/NetworkManage.hpp"
#include <unistd.h>

class ElentLoop
{
	private:
		std::vector<ServerConfig>	_config;
		NetworkManage				_network;
	
	public:
		ElentLoop();
		ElentLoop(std::vector<ServerConfig> config, NetworkManage network);
		ElentLoop& operator=(const ElentLoop& other);
		~ElentLoop();

		void accept_sequential();
};

#endif
