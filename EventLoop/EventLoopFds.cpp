#include "EventLoop/EventLoop.hpp"

void EventLoop::addPollFd(int fd, short events)
{
	pollfd entry;

	entry.fd = fd;
	entry.events = events;
	entry.revents = 0;
	_fdsPoll.push_back(entry);
}

// Marks the fd as stale so a pending event from this poll round
// is not delivered to a new fd that reuses the same number.
void EventLoop::removePollFd(int fd)
{
	for (size_t i = 0; i < _fdsPoll.size(); i++)
	{
		if (_fdsPoll[i].fd == fd)
		{
			_fdsPoll.erase(_fdsPoll.begin() + i);
			break;
		}
	}
	_staleFds.insert(fd);
}

void EventLoop::setClientEvents(int clientFd, short events)
{
	getClient(clientFd).getPullFd().events = events;
	for (size_t i = 0; i < _fdsPoll.size(); i++)
	{
		if (_fdsPoll[i].fd == clientFd)
			_fdsPoll[i].events = events;
	}
}

// Erasing the ClientRequest deletes its Cgi, which kills the child
// and closes the pipes, so the pipe fds leave poll first.
void EventLoop::closeClientFd(int clientFd)
{
	removeCgiFds(clientFd, false);
	_cgiClients.erase(clientFd);
	removePollFd(clientFd);
	close(clientFd);
	_lastActivity.erase(clientFd);
	_clientsRequest.erase(clientFd);
}
