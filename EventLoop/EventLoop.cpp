
#include "EventLoop/EventLoop.hpp"

ElentLoop::ElentLoop()
{};

ElentLoop::ElentLoop(std::vector<ServerConfig> config, NetworkManage network) 
	: _config(config), _network(network)
{};

ElentLoop& ElentLoop::operator=(const ElentLoop& other)
{
	if (this != &other)
	{
		_config = other._config;
		_network = other._network;
	}
	return (*this);
}

ElentLoop::~ElentLoop()
{};
