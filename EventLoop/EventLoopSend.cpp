#include "EventLoop/EventLoop.hpp"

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
	startNextRequest(clientFd);
	return (false);
}

// Keep-alive: reset the client for its next request and parse the
// pipelined bytes that may already be waiting in the parser buffer.
void	EventLoop::startNextRequest(int clientFd)
{
	ClientRequest& client = getClient(clientFd);

	client.clearResponseBuffer();
	client.getParser().resetParser();
	client.getHttpResponse().resetHttpResponse();
	setClientEvents(clientFd, POLLIN);
	feedParser(clientFd, "", 0);
}
