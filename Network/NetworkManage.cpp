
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

void NetworkManage::initialize()
{
	// config for config
	for (std::size_t i = 0; i < _serverConfig.size(); i++)
	{
		// interface for interface
		for (std::size_t x = 0; x < _serverConfig[i].getInterfaces().size(); x++)
		{
			ListeningSocket socket = ListeningSocket(_serverConfig[i].getInterfaces()[x]);

			// init Socket with ip and port
			socket.initialize();
			socket.setServerConfig(_serverConfig[i]);
			_listeningSockets.push_back(socket);
		}
	}
}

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
