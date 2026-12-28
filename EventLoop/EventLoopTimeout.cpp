#include "EventLoop/EventLoop.hpp"

void EventLoop::checkTimeouts()
{
	time_t now = time(NULL);

	checkCgiTimeouts(now);
	checkClientTimeouts(now);
}

// tryFinish() reaps finished children and kills the ones past
// CGI_TIMEOUT (the Cgi then reports 504).
void EventLoop::checkCgiTimeouts(time_t now)
{
	std::vector<int> clients(_cgiClients.begin(), _cgiClients.end());

	for (size_t i = 0; i < clients.size(); i++)
	{
		Cgi* cgi = getClient(clients[i]).getCgi();

		if (cgi == NULL)
			_cgiClients.erase(clients[i]);
		else if (cgi->tryFinish(now))
			finishCgi(clients[i]);
	}
}

// A client silent for CLIENT_TIMEOUT gets a 408 and is closed. If it
// still has not read a pending response after that, it is dropped.
void EventLoop::checkClientTimeouts(time_t now)
{
	std::vector<int> expired;

	for (std::map<int, time_t>::iterator it = _lastActivity.begin(); it != _lastActivity.end(); ++it)
	{
		if (now - it->second >= CLIENT_TIMEOUT && !getClient(it->first).hasCgi())
			expired.push_back(it->first);
	}
	for (size_t i = 0; i < expired.size(); i++)
	{
		if (getClient(expired[i]).getResponseBuffer().empty())
			sendTimeoutResponse(expired[i]);
		else
			closeClientFd(expired[i]);
	}
}

void EventLoop::sendTimeoutResponse(int clientFd)
{
	ClientRequest& client = getClient(clientFd);
	HttpResponse& response = client.getHttpResponse();

	std::cout << YELLOW << "[EventLoop] Client timeout: " << clientFd << "\n" << RESET;
	response.resetHttpResponse();
	response.setHeader("Connection", "close");
	response.setHttpErrorResponse(408, HttpRequest(), *client.getServerConfig());
	queueResponse(clientFd, response.getFinalResponse(), true);
	_lastActivity[clientFd] = time(NULL);
}
