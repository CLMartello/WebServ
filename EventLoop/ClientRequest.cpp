#include "EventLoop/ClientRequest.hpp"

ClientRequest::ClientRequest(){};

ClientRequest::ClientRequest(int id) : _id(id) {};

ClientRequest::~ClientRequest(){};

ClientRequest& ClientRequest::operator=(const ClientRequest& other)
{
	if (this != &other)
	{
		this->_id = other._id;
		this->_clientFd = other._clientFd;
		this->_parser = other._parser;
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