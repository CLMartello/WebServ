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

	ClientRequest& client = getClient(clientFd);
	const ServerConfig* serverConfig = client.getServerConfig();
	if (serverConfig == NULL)
		return (-1);
	_lastActivity[clientFd] = time(NULL);

	client.getParser().setMaximumBodySize(serverConfig->getMaxBodySize());
	ParseResult result = client.getParser().parse(client, buffer, bytes, *serverConfig);

	if (result._parsingStatus == COMPLETE && client.hasCgi())
		registerCgiFds(clientFd);
	else if (result._parsingStatus == COMPLETE || result._parsingStatus == ERROR)
		queueResponse(clientFd, client.getHttpResponse().getFinalResponse(),
			client.getHttpRequest().getCloseConnection() || result._parsingStatus == ERROR);
	return (bytes);
}

// After a parse error the rest of the buffer is garbage, so the
// connection is closed; "Connection: close" tells the client so.
void	EventLoop::queueResponse(int clientFd, const std::string& response, bool closeAfter)
{
	std::string	out = response;
	size_t		headEnd = out.find("\r\n\r\n");
	size_t		found = out.find("Connection: close");

	if (closeAfter && headEnd != std::string::npos && (found == std::string::npos || found > headEnd))
		out.insert(out.find("\r\n") + 2, "Connection: close\r\n");
	getClient(clientFd).setResponseBuffer(out, closeAfter);
	setClientEvents(clientFd, POLLOUT);
}

// Returns true when the connection must be closed.
bool	EventLoop::sendWithPoll(int clientFd)
{
	ClientRequest& client = getClient(clientFd);
	const std::string& buffer = client.getResponseBuffer();
	std::size_t bytesSent = client.getResponseBytesSent();

	ssize_t sent = send(clientFd, buffer.data() + bytesSent, buffer.size() - bytesSent, MSG_NOSIGNAL);
	if (sent <= 0)
		return (true);
	_lastActivity[clientFd] = time(NULL);
	client.advanceResponseBytes(static_cast<std::size_t>(sent));
	if (client.getResponseBytesSent() < buffer.size())
		return (false);
	if (client.getCloseAfterResponse())
		return (true);

	client.clearResponseBuffer();
	setClientEvents(clientFd, POLLIN);
	client.getParser().resetParser();
	client.getHttpResponse().resetHttpResponse();
	return (false);
}
