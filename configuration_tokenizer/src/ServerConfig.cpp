#include "../includes/ServerConfig.hpp"

ServerConfig::ServerConfig()
	: _maxBodySize(0)
{};

ServerConfig::ServerConfig(const ServerConfig& other)
	: _interfaces(other._interfaces), _root(other._root), _name(other._name),
	  _maxBodySize(other._maxBodySize), _errorPages(other._errorPages),
	  _locations(other._locations)
{};

ServerConfig& ServerConfig::operator=(const ServerConfig& other)
{
	if (this != &other)
	{
		_interfaces = other._interfaces;
		_root = other._root;
		_name = other._name;
		_maxBodySize = other._maxBodySize;
		_errorPages = other._errorPages;
		_locations = other._locations;
	}
	return (*this);
}

ServerConfig::~ServerConfig()
{};

const std::vector<_interfaceStruct>& ServerConfig::getInterface() const
{
	return (_interfaces);
}

const std::string& ServerConfig::getName() const
{
	return (_name);
}

void ServerConfig::addInterface(const std::string& host, int port)
{
	_interfaceStruct interfaceConfig;
	interfaceConfig._host = host;
	interfaceConfig._port = port;
	_interfaces.push_back(interfaceConfig);
}

void ServerConfig::setName(const std::string& name)
{
	_name = name;
}
