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
#include <poll.h>
#include <vector>

class ElentLoop
{
	private:
		std::vector<ServerConfig>	_config;
		std::vector<pollfd> 		_fdsPoll;
		NetworkManage				_network;
		
	public:
		ElentLoop();
		ElentLoop(std::vector<ServerConfig> config, NetworkManage network);
		ElentLoop& operator=(const ElentLoop& other);
		~ElentLoop();

		//helpers
		void	acceptConnection(int serverFd);
		void	acceptConnectionWithPoll(int serverFd);
		void 	readClient(int clientFd);
		void 	readClientWithPoll(int clientFd);

		// funcion only test
		void	acceptSequential();
		
		void	acceptPoll();
		void	createPoll();
};

#endif
