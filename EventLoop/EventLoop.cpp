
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
	for (size_t i = 0; i < _clientsRequest.size(); i++)
	{
		if (_clientsRequest[i].getId() == id)
			return (_clientsRequest[i]);
	}
	throw std::runtime_error("[EventLoop] There is no client with this ID"); 
}


ssize_t	EventLoop::accionForRead(int clientFd)
{
	char buffer[4096];

	//I read bits from the client
	ssize_t bytes = recv(clientFd, buffer, sizeof(buffer), 0);
	if (bytes <= 0)
		return (bytes);
	std::cout << BLUE;
    std::cout.write(buffer, bytes);
    std::cout << RESET;

	// Shearh Config server
	const ServerConfig* serverConfig = getClient(clientFd).getServerConfig();
	if (serverConfig == NULL)
		throw std::runtime_error("[EventLoop] Client without base server configuration");

	// Parser request
	getClient(clientFd).getParser().setMaximumBodySize(serverConfig->getMaxBodySize());
	ParseResult result = getClient(clientFd).getParser().parse(getClient(clientFd), buffer, bytes, *serverConfig);

	if (result._parsingStatus == COMPLETE || result._parsingStatus == ERROR)
	{
		std::string response = getClient(clientFd).getHttpResponse().getFinalResponse();
		ssize_t sent = send(clientFd, response.c_str(), response.size(), 0);

		// If close connection my side
		if (getClient(clientFd).getHttpRequest().getCloseConnection())
			return (0);
		
		getClient(clientFd).getParser().resetParser();
		getClient(clientFd).getHttpResponse().resetHttpResponse();

		if (sent == -1)
			std::cerr << "Error sending response" << std::endl;
	}
	return (bytes);
}

void EventLoop::removeClient(int clientFd)
{
    close(clientFd);

    for (std::size_t i = 0; i < _fdsPoll.size(); ++i)
    {
        if (_fdsPoll[i].fd == clientFd)
        {
            _fdsPoll.erase(_fdsPoll.begin() + i);
            break;
        }
    }

    for (std::size_t i = 0; i < _clientsRequest.size(); ++i)
    {
        if (_clientsRequest[i].getId() == clientFd)
        {
            _clientsRequest.erase(_clientsRequest.begin() + i);
            break;
        }
    }
}