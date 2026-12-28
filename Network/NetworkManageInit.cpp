#include "./Network/NetworkManage.hpp"

static ListeningSocket* findSameInterface(std::vector<ListeningSocket>& sockets,
										const _interfaceStruct& iface)
{
	for (size_t i = 0; i < sockets.size(); i++)
	{
		if (sockets[i].sameInterface(iface))
			return (&sockets[i]);
	}
	return (NULL);
}

// One socket per host:port. Other server blocks on the same host:port
// become virtual hosts of that socket, chosen later by the Host header.
void NetworkManage::initialize()
{
	for (size_t i = 0; i < _serverConfig.size(); i++)
	{
		const std::vector<_interfaceStruct>& ifaces = _serverConfig[i].getInterfaces();

		for (size_t x = 0; x < ifaces.size(); x++)
		{
			ListeningSocket* existing = findSameInterface(_listeningSockets, ifaces[x]);
			if (existing != NULL)
			{
				existing->addServerConfig(_serverConfig[i]);
				continue;
			}
			ListeningSocket socket(ifaces[x]);
			socket.initialize();
			socket.setServerConfig(_serverConfig[i]);
			_listeningSockets.push_back(socket);
		}
	}
}
