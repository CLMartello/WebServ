#include "EventLoop/EventLoop.hpp"

// The client socket stops being polled for input while its CGI runs;
// only the CGI pipes are watched until the response is ready.
void EventLoop::registerCgiFds(int clientFd)
{
	Cgi* cgi = getClient(clientFd).getCgi();

	_cgiClients.insert(clientFd);
	setClientEvents(clientFd, 0);
	if (cgi->getReadFd() >= 0)
	{
		addPollFd(cgi->getReadFd(), POLLIN);
		_cgiFdToClient[cgi->getReadFd()] = clientFd;
	}
	if (cgi->getWriteFd() >= 0)
	{
		addPollFd(cgi->getWriteFd(), POLLOUT);
		_cgiFdToClient[cgi->getWriteFd()] = clientFd;
	}
}

void EventLoop::handleCgiEvent(int cgiFd, short revents)
{
	int clientFd = _cgiFdToClient[cgiFd];

	if (!_clientsRequest.count(clientFd) || getClient(clientFd).getCgi() == NULL)
	{
		removePollFd(cgiFd);
		_cgiFdToClient.erase(cgiFd);
		return;
	}
	Cgi* cgi = getClient(clientFd).getCgi();
	short pipeEnd = POLLERR | POLLHUP | POLLNVAL;
	// stdin pipe: an error means the script closed it, so never write then.
	if (cgiFd == cgi->getWriteFd())
	{
		if (revents & pipeEnd)
			cgi->onInputClosed();
		else if (revents & POLLOUT)
			cgi->onWritable();
	}
	// stdout pipe: POLLIN first, so output sent before a hangup is read.
	else if (cgiFd == cgi->getReadFd())
	{
		if (revents & POLLIN)
			cgi->onReadable();
		else if (revents & pipeEnd)
			cgi->onOutputClosed();
	}
	updateCgi(clientFd);
}

// The Cgi closes its own pipes (end of body, EOF, errors); drop those
// fds from poll right away so poll never watches a closed fd.
void EventLoop::updateCgi(int clientFd)
{
	removeCgiFds(clientFd, true);
	if (getClient(clientFd).getCgi()->tryFinish(time(NULL)))
		finishCgi(clientFd);
}

// onlyClosed == true: remove only the fds the Cgi has already closed.
void EventLoop::removeCgiFds(int clientFd, bool onlyClosed)
{
	Cgi* cgi = getClient(clientFd).getCgi();
	std::vector<int> toRemove;

	for (std::map<int, int>::iterator it = _cgiFdToClient.begin(); it != _cgiFdToClient.end(); ++it)
	{
		if (it->second != clientFd)
			continue;
		bool stillOpen = (cgi != NULL && (it->first == cgi->getReadFd() || it->first == cgi->getWriteFd()));
		if (!onlyClosed || !stillOpen)
			toRemove.push_back(it->first);
	}
	for (size_t i = 0; i < toRemove.size(); i++)
	{
		removePollFd(toRemove[i]);
		_cgiFdToClient.erase(toRemove[i]);
	}
}

void EventLoop::finishCgi(int clientFd)
{
	ClientRequest& client = getClient(clientFd);
	FileResult result = client.getCgi()->getResult();
	HttpResponse& response = client.getHttpResponse();

	removeCgiFds(clientFd, false);
	_cgiClients.erase(clientFd);
	client.clearCgi();
	if (result.status >= 400 && result.body.empty())
		response.setHttpErrorResponse(result.status, client.getHttpRequest(), *client.getServerConfig());
	else
		response.setHttpCgiResponse(result, client.getHttpRequest());
	queueResponse(clientFd, response.getFinalResponse(), client.getHttpRequest().getCloseConnection());
	_lastActivity[clientFd] = time(NULL);
}
