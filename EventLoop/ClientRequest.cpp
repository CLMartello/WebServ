#include "EventLoop/ClientRequest.hpp"
#include <stdexcept>

ClientRequest::ClientRequest()
	: _id(0), _serverConfig(NULL), _responseBytesSent(0), _closeAfterResponse(false), _cgi(NULL), _listener(NULL)
{};

ClientRequest::ClientRequest(int id)
	: _id(id), _serverConfig(NULL), _responseBytesSent(0), _closeAfterResponse(false), _cgi(NULL), _listener(NULL)
{};

ClientRequest::ClientRequest(const ClientRequest& other)
	: _id(other._id)
	, _clientFd(other._clientFd)
	, _parser(other._parser)
	, _httpRequest(other._httpRequest)
	, _routing(other._routing)
	, _httpResponse(other._httpResponse)
	, _serverConfig(other._serverConfig)
	, _responseBuffer(other._responseBuffer)
	, _responseBytesSent(other._responseBytesSent)
	, _closeAfterResponse(other._closeAfterResponse)
	, _cgi(NULL)
	, _listener(other._listener)
{
	if (other._cgi != NULL)
		throw std::runtime_error("[ClientRequest] Cannot copy a client associated with a CGI");
}

ClientRequest::~ClientRequest()
{
    clearCgi();
}

ClientRequest& ClientRequest::operator=(const ClientRequest& other)
{
	if (this != &other)
	{
		if (_cgi != NULL || other._cgi != NULL)
			throw std::runtime_error("[ClientRequest] Cannot assign a client associated with a CGI");

		this->_id = other._id;
		this->_clientFd = other._clientFd;
		this->_parser = other._parser;
		this->_httpRequest = other._httpRequest;
		this->_routing = other._routing;
		this->_httpResponse = other._httpResponse;
		this->_serverConfig = other._serverConfig;
		this->_responseBuffer = other._responseBuffer;
		this->_responseBytesSent = other._responseBytesSent;
		this->_closeAfterResponse = other._closeAfterResponse;
		this->_listener = other._listener;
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

const std::string& ClientRequest::getResponseBuffer() const
{
	return (_responseBuffer);
};

std::size_t ClientRequest::getResponseBytesSent() const
{
	return (_responseBytesSent);
};

bool ClientRequest::getCloseAfterResponse() const
{
	return (_closeAfterResponse);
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

void ClientRequest::setResponseBuffer(const std::string& response, bool closeAfterResponse)
{
	_responseBuffer = response;
	_responseBytesSent = 0;
	_closeAfterResponse = closeAfterResponse;
}

void ClientRequest::advanceResponseBytes(std::size_t bytes)
{
	_responseBytesSent += bytes;
}

void ClientRequest::clearResponseBuffer()
{
	_responseBuffer.clear();
	_responseBytesSent = 0;
	_closeAfterResponse = false;
}

void ClientRequest::setHttpResponse(const HttpResponse& httpResponse)
{
	_httpResponse = httpResponse;
};

Cgi* ClientRequest::getCgi() const
{
    return _cgi;
}

void ClientRequest::setCgi(Cgi* cgi)
{
    clearCgi();
    _cgi = cgi;
}

bool ClientRequest::hasCgi() const
{
    return _cgi != NULL;
}

void ClientRequest::clearCgi()
{
    if (_cgi)
    {
        delete _cgi;
        _cgi = NULL;
    }
}