#include "EventLoop/EventLoop.hpp"

EventLoop::EventLoop()
{};

EventLoop::EventLoop(std::vector<ServerConfig> config, NetworkManage network)
	: _config(config), _network(network)
{};

EventLoop& EventLoop::operator=(const EventLoop& other)
{
	if (this != &other)
	{
		_config = other._config;
		_network = other._network;
	}
	return (*this);
}

EventLoop::~EventLoop()
{};

ClientRequest&	EventLoop::getClient(int id)
{
	return(_clientsRequest[id]);
}
