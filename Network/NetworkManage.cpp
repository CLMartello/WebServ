
#include "./Network/NetworkManage.hpp"

NetworkManage::NetworkManage() : _serverConfig()
{};

NetworkManage::NetworkManage(std::vector<ServerConfig> serverConfig): _serverConfig(serverConfig) 
{};

NetworkManage& NetworkManage::operator=(const NetworkManage& other)
{
	if (this != &other)
	{
		_listeningSockets = other._listeningSockets;
		_serverConfig = other._serverConfig;
	}
	return (*this);
}

NetworkManage::~NetworkManage()
{};

std::vector<ListeningSocket> NetworkManage::getSockets()
{
	return (_listeningSockets);
}

const ListeningSocket* NetworkManage::getSocket(int fd) const
{
	for (size_t i = 0; i < _listeningSockets.size(); i++)
	{
		if (_listeningSockets[i].getFd() == fd)
			return (&_listeningSockets[i]);
	}
	return (NULL);
}
