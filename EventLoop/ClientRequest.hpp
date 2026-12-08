#ifndef CLIENTREQUEST_HPP
#define CLIENTREQUEST_HPP

#include "HTTP/HttpRequest.hpp"
#include "Routing/Routing.hpp"
#include "Responses/HttpResponse.hpp"
#include "HTTP/Parser.hpp"
#include <unistd.h>
#include <poll.h>
#include <vector>

class ClientRequest
{
	private:
		int				_id;
		pollfd			_clientFd;
		Parser			_parser;
		HttpRequest		_httpRequest;
		Routing			_routing;
		HttpResponse	_httpResponse;

	public:
		ClientRequest();
		ClientRequest(int id);
		ClientRequest& operator=(const ClientRequest& other);
		~ClientRequest();

		int				getId();
		pollfd&			getPullFd();
		Parser&			getParser();
		HttpRequest&	getHttpRequest();
		Routing&		getRouting();
		HttpResponse&	getHttpResponse();

		void	setId(int id);
		void	setPullFd(const pollfd& clientFd);
		void	setParser(const Parser& parser);
		void	setHttpRequest(const HttpRequest& httpRequest);
		void	setRouting(const Routing& routing);
		void	setHttpResponse(const HttpResponse& httpResponse);
};

#endif