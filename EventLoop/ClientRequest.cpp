#include "EventLoop/ClientRequest.hpp"

ClientRequest::ClientRequest() : _id(0), _serverConfig(NULL) {};

ClientRequest::ClientRequest(int id) : _id(id), _serverConfig(NULL) {};

ClientRequest::~ClientRequest(){};

ClientRequest& ClientRequest::operator=(const ClientRequest& other)
{
	if (this != &other)
	{
		this->_id = other._id;
		this->_clientFd = other._clientFd;
		this->_parser = other._parser;
		this->_httpRequest = other._httpRequest;
		this->_routing = other._routing;
		this->_httpResponse = other._httpResponse;
		this->_serverConfig = other._serverConfig;
	}
	return (*this);
};

int ClientRequest::getId()
{
	return (_id);
};

pollfd& ClientRequest::getPullFd()
{
	return (_clientFd);
};

Parser& ClientRequest::getParser()
{
	return (_parser);
};

HttpRequest& ClientRequest::getHttpRequest()
{
	return (_httpRequest);
};

Routing& ClientRequest::getRouting()
{
	return (_routing);
};

HttpResponse& ClientRequest::getHttpResponse()
{
	return (_httpResponse);
};

const ServerConfig* ClientRequest::getServerConfig() const
{
	return (_serverConfig);
};

void ClientRequest::setId(int id)
{
	_id = id;
};

void ClientRequest::setPullFd(const pollfd& clientFd)
{
	_clientFd = clientFd;
};

void ClientRequest::setParser(const Parser& parser)
{
	_parser = parser;
};

void ClientRequest::setHttpRequest(const HttpRequest& httpRequest)
{
	_httpRequest = httpRequest;
};

void ClientRequest::setRouting(const Routing& routing)
{
	_routing = routing;
};

void ClientRequest::setServerConfig(const ServerConfig* serverConfig)
{
	_serverConfig = serverConfig;
};


void ClientRequest::setHttpResponse(const HttpResponse& httpResponse)
{
	_httpResponse = httpResponse;
};