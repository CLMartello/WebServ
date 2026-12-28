#include "EventLoop/EventLoop.hpp"

void EventLoop::handleClientEvent(int clientFd, short revents)
{
	if ((revents & (POLLERR | POLLNVAL)) || ((revents & POLLHUP) && !(revents & POLLIN)))
		return (closeClientFd(clientFd));
	if ((revents & POLLOUT) && sendWithPoll(clientFd))
		return (closeClientFd(clientFd));

	ClientRequest& client = getClient(clientFd);
	if ((revents & POLLIN) && !client.hasCgi() && client.getResponseBuffer().empty())
		readClientWithPoll(clientFd);
}

// recv() is only called after POLLIN, so 0 or -1 both mean the
// connection is over. errno is never inspected after recv/send.
void EventLoop::readClientWithPoll(int clientFd)
{
	ssize_t bytes = accionForRead(clientFd);

	if (bytes <= 0)
	{
		std::cout << YELLOW << "[EventLoop] Client disconnected: " << clientFd << "\n" << RESET;
		closeClientFd(clientFd);
	}
}

ssize_t	EventLoop::accionForRead(int clientFd)
{
	char buffer[4096];

	ssize_t bytes = recv(clientFd, buffer, sizeof(buffer), 0);
	if (bytes <= 0)
		return (bytes);
	std::cout << BLUE;
	std::cout.write(buffer, bytes);
	std::cout << RESET;

	_lastActivity[clientFd] = time(NULL);
	if (!feedParser(clientFd, buffer, static_cast<size_t>(bytes)))
		return (-1);
	return (bytes);
}

// Gives bytes to the parser (size 0 = only what it already buffered,
// e.g. a pipelined request) and queues the response when it is ready.
bool	EventLoop::feedParser(int clientFd, const char* data, size_t size)
{
	ClientRequest& client = getClient(clientFd);
	const ServerConfig* serverConfig = client.getServerConfig();

	if (serverConfig == NULL)
		return (false);
	client.getParser().setMaximumBodySize(serverConfig->getMaxBodySize());
	ParseResult result = client.getParser().parse(client, data, size, *serverConfig);

	if (result._parsingStatus == COMPLETE && client.hasCgi())
		registerCgiFds(clientFd);
	else if (result._parsingStatus == COMPLETE || result._parsingStatus == ERROR)
		queueResponse(clientFd, client.getHttpResponse().getFinalResponse(),
			client.getHttpRequest().getCloseConnection() || result._parsingStatus == ERROR);
	return (true);
}
