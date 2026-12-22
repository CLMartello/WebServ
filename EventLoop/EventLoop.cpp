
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
		sendWithPoll(clientFd, &response);
	}
	return (bytes);
}

bool	EventLoop::sendWithPoll(int clientFd, const std::string* response)
{
	ClientRequest& client = getClient(clientFd);

	if (response != NULL)
	{
		client.setResponseBuffer(*response, client.getHttpRequest().getCloseConnection());
		client.getPullFd().events = POLLOUT;
		getFdPoll(client.getId()).events = POLLOUT;
		return (false);
	}

	const std::string& buffer = client.getResponseBuffer();
	std::size_t bytesSent = client.getResponseBytesSent();

	ssize_t sent = send(clientFd, buffer.data() + bytesSent, buffer.size() - bytesSent, MSG_NOSIGNAL);
	if (sent == 0)
		return (true);
	if (sent < 0)
		return (false);

	client.advanceResponseBytes(static_cast<std::size_t>(sent));
	if (client.getResponseBytesSent() < buffer.size())
		return (false);

	client.clearResponseBuffer();
	client.getPullFd().events = POLLIN;
	getFdPoll(client.getId()).events = POLLIN;

	if (client.getCloseAfterResponse())
		return (true);

	client.getParser().resetParser();
	client.getHttpResponse().resetHttpResponse();
	return (false);
}
