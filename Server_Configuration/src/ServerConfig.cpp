#include "../includes/ServerConfig.hpp"
#include <algorithm>

ServerConfig::ServerConfig() : _maxBodySize(1048576) {}//maxBodySize defaults to 1MB
ServerConfig::ServerConfig(const ServerConfig &other)
	: _interfaces(other._interfaces),
	  _root(other._root),
	  _name(other._name),
	  _maxBodySize(other._maxBodySize),
	  _errorPages(other._errorPages),
	  _locations(other._locations)
{}
ServerConfig& ServerConfig::operator=(const ServerConfig &other)
{
	if (this != &other)
	{
		_interfaces = other._interfaces;
		_root = other._root;
		_name = other._name;
		_maxBodySize = other._maxBodySize;
		_errorPages = other._errorPages;
		_locations = other._locations;
	}
	return *this;
}
ServerConfig::~ServerConfig() {}

//helpers
const LocationConfig*	ServerConfig::findLocation(const std::string& uri)const
{
	size_t	uriLen = uri.find('?');
	if (uriLen == std::string::npos)
		uriLen = uri.size();

	const LocationConfig*	best = NULL;
	size_t	bestLen = 0;

	for (size_t i = 0; i < _locations.size(); i++)
	{
		const std::string&	path = _locations[i].getPath();
		size_t	pathLen = path.size();
		if (pathLen == 0 || pathLen > uriLen || uri.compare(0, pathLen, path) != 0)
			continue;

		bool	boundaryOk = (path == "/")
			|| (uriLen == pathLen)
			|| (path[pathLen - 1] == '/')
			|| (uri[pathLen] == '/');

		if (boundaryOk && (best == NULL || pathLen > bestLen))
		{
			best = &_locations[i];
			bestLen = pathLen;
		}
	}
	return best;
}
const std::string&	ServerConfig::getRootFor(const LocationConfig& location)const
{
	if (location.hasRoot())
		return location.getRoot();
	return _root;
}

//getters
const std::vector<_interfaceStruct>&	ServerConfig::getInterfaces()const {return _interfaces;}
const std::string&						ServerConfig::getRoot()const {return _root;}
const std::string&						ServerConfig::getName()const {return _name;}
size_t									ServerConfig::getMaxBodySize()const {return _maxBodySize;}
const std::map<int, std::string>&		ServerConfig::getErrorPages()const {return _errorPages;}
const std::vector<LocationConfig>&		ServerConfig::getLocations()const {return _locations;}

//setters
void	ServerConfig::addInterface(const std::string& host, int port)
{
	_interfaceStruct new_if={host, port};
	_interfaces.push_back(new_if);
}
void	ServerConfig::setRoot(const std::string& root) {_root = root;}
void	ServerConfig::setName(const std::string& name) {_name = name;}
void	ServerConfig::setMaxBodySize(size_t bytes) {_maxBodySize = bytes;}
void	ServerConfig::addErrorPage(int code, const std::string& path) {_errorPages[code] = path;}
void	ServerConfig::addLocation(const LocationConfig& location){_locations.push_back(location);}

void 	ServerConfig::applyLocationRootDefaults()
{
    for (std::size_t i = 0; i < _locations.size(); ++i)
    {
        if (!_locations[i].hasRoot())
            _locations[i].setRoot(_root);
    }
}