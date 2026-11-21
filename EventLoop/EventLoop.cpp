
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
		_parsers = other._parsers;
	}
	return (*this);
}

ElentLoop::~ElentLoop()
{};


ssize_t	ElentLoop::accionForRead(int clientFd)
{
	char buffer[4096];

	//I read bits from the client
	ssize_t bytes = recv(clientFd, buffer, sizeof(buffer), 0);
	if (bytes <= 0)
		return (bytes);


	// I carry out all kinds of actions. (CARO | ADE)
	std::cout << "Client FD: " << clientFd << std::endl;
    std::cout.write(buffer, bytes);
    std::cout << std::endl;

	ParseResult result = _parsers[clientFd].parse(buffer, bytes);
	if (result._parsingStatus == COMPLETE)
	{

		// Once it’s complete, I return whatever I’m told to, as a string or bits. (CARO)
		std::string response =
			"HTTP/1.1 200 OK\r\n"
			"Content-Type: text/plain\r\n"
			"Content-Length: 3\r\n"
			"Connection: keep-alive\r\n"
			"\r\n"
			"OK\n";



		// Responsibility of the EventLoop
		ssize_t sent = send(clientFd, response.c_str(), response.size(), 0);

		if (sent == -1)
			std::cerr << "Error sending response" << std::endl;
		else
			_parsers.erase(clientFd);
	}
	return (bytes);
}