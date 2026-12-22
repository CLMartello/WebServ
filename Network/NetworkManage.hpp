
#ifndef NETWORCKMANAGE_HPP
#define NETWORCKMANAGE_HPP

#include "Server_Configuration/includes/ServerConfig.hpp"
#include "./Network/ListeningSocket/ListeningSocket.hpp"
#include <vector>

class NetworkManage
{
	private:
		std::vector<ListeningSocket>	_listeningSockets;
		std::vector<ServerConfig>		_serverConfig;

	public:
		NetworkManage();
		NetworkManage(std::vector<ServerConfig> serverConfig);
		NetworkManage& operator=(const NetworkManage& other);
		~NetworkManage();
		
		void							initialize();
		std::vector<ListeningSocket>	getSockets();
		const ListeningSocket*			getSocket(int fd) const;
};

#endif
