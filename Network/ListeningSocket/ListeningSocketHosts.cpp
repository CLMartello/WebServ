#include "ListeningSocket.hpp"
#include "HTTP/ParserUtils.hpp"

// Another server block on the same host:port: a virtual host.
void ListeningSocket::addServerConfig(const ServerConfig& config)
{
	_serverConfigs.push_back(config);
}

// The server whose server_name matches the Host header, or the
// default one (the first declared on this host:port).
const ServerConfig* ListeningSocket::findServerConfig(const std::string& hostName) const
{
	if (_serverConfigs.empty())
		return (NULL);
	for (size_t i = 0; i < _serverConfigs.size(); i++)
	{
		if (!hostName.empty() && strCmpCaseInsensitive(_serverConfigs[i].getName(), hostName))
			return (&_serverConfigs[i]);
	}
	return (&_serverConfigs[0]);
}

bool ListeningSocket::sameInterface(const _interfaceStruct& other) const
{
	return (_config._host == other._host && _config._port == other._port);
}
