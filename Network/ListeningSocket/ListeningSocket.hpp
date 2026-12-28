
#ifndef LISTENINGSOCKET_HPP
#define LISTENINGSOCKET_HPP

#include "Server_Configuration/includes/ServerConfig.hpp"
#include "Network/ListeningSocket/SocketAddress.hpp"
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
		std::vector<ServerConfig>	_serverConfigs;	// [0] is the default server
		sockaddr_in			_addr;
		int					_fd;

		
	public:
		ListeningSocket();
		ListeningSocket(const _interfaceStruct& config);
		ListeningSocket(const ListeningSocket& other);
		ListeningSocket& operator=(const ListeningSocket& other);
		~ListeningSocket();

		int				getFd()	const;
		void			printAddres();
		void			initialize();
		void			setServerConfig(const ServerConfig& config);
		const ServerConfig*	getServerConfig() const;

		// ListeningSocketHosts.cpp
		void				addServerConfig(const ServerConfig& config);
		const ServerConfig*	findServerConfig(const std::string& hostName) const;
		bool				sameInterface(const _interfaceStruct& other) const;
};

#endif
