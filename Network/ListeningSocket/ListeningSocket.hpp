/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ListeningSocket.hpp		                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: frnicola <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 17:44:00 by frnicola          #+#    #+#             */
/*   Updated: 2026/10/31 17:44:03 by frnicola         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef LISTENINGSOCKET_HPP
#define LISTENINGSOCKET_HPP

#include "configuration_tokenizer/includes/ServerConfig.hpp"
#include <netinet/in.h>
#include <netinet/in.h>
#include <cstring>
#include <stdexcept>
#include <sys/socket.h>
#include <cerrno>
#include <string>
#include <arpa/inet.h>
#include <iostream>
#include <fcntl.h>

class	ListeningSocket
{
	private:
		_interfaceStruct	_config;
		ServerConfig		_serverConfig;
		sockaddr_in			_addr;
		int					_fd;

		
	public:
		ListeningSocket();
		ListeningSocket(const _interfaceStruct& config);
		ListeningSocket& operator=(const ListeningSocket& other);
		~ListeningSocket();

		int				getFd()	const;
		void			printAddres();
		void			initialize();
		void			setServerConfig(ServerConfig config);
		ServerConfig	getServerConfig();
};

#endif
