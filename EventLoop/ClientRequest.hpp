#ifndef CLIENTREQUEST_HPP
#define CLIENTREQUEST_HPP

#include "HTTP/HttpRequest.hpp"
#include "Routing/Routing.hpp"
#include "Responses/HttpResponse.hpp"
#include "Server_Configuration/includes/ServerConfig.hpp"
#include "HTTP/Parser.hpp"
#include "Cgi/Cgi.hpp"
#include <unistd.h>
#include <poll.h>
#include <string>
#include <vector>

class ListeningSocket;

class ClientRequest
{
	private:
		int				_id;
		pollfd			_clientFd;
		Parser			_parser;
		HttpRequest		_httpRequest;
		Routing			_routing;
		HttpResponse	_httpResponse;
		const ServerConfig*	_serverConfig;
		std::string		_responseBuffer;
		std::size_t		_responseBytesSent;
		bool			_closeAfterResponse;
		Cgi* 			_cgi;
		const ListeningSocket*	_listener;

	public:
		ClientRequest();
		ClientRequest(int id);
		ClientRequest(const ClientRequest& other);
		ClientRequest& operator=(const ClientRequest& other);
		~ClientRequest();

		int				getId();
		pollfd&			getPullFd();
		Parser&			getParser();
		HttpRequest&	getHttpRequest();
		Routing&		getRouting();
		HttpResponse&	getHttpResponse();
		const ServerConfig*	getServerConfig() const;
		const std::string&	getResponseBuffer() const;
		std::size_t		getResponseBytesSent() const;
		bool			getCloseAfterResponse() const;

		void	setId(int id);
		void	setPullFd(const pollfd& clientFd);
		void	setParser(const Parser& parser);
		void	setHttpRequest(const HttpRequest& httpRequest);
		void	setRouting(const Routing& routing);
		void	setHttpResponse(const HttpResponse& httpResponse);
		void	setServerConfig(const ServerConfig* serverConfig);
		void	setResponseBuffer(const std::string& response, bool closeAfterResponse);
		void	advanceResponseBytes(std::size_t bytes);
		void	clearResponseBuffer();

		// CGI
		Cgi*			getCgi() const;
    	void			setCgi(Cgi* cgi);
    	bool			hasCgi() const;
    	void			clearCgi();

		// ClientRequestHost.cpp
		void				setListener(const ListeningSocket* listener);
		const ServerConfig&	selectServer(const ServerConfig& fallback);
};

#endif