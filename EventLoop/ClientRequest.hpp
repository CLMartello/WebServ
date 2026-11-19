#ifndef CLIENTREQUEST_HPP
#define CLIENTREQUEST_HPP

#include "HTTP/Parser.hpp"
#include <unistd.h>
#include <poll.h>
#include <vector>

class ClientRequest
{
	private:
		int		_id;
		pollfd	_clientFd;
		Parser	_parser;

	public:
		ClientRequest();
		ClientRequest(int id);
		ClientRequest& operator=(const ClientRequest& other);
		~ClientRequest();

		int		getId();
		pollfd&	getPullFd();
		Parser&	getParser();
};

#endif