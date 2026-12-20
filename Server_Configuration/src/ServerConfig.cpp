#include "../includes/ServerConfig.hpp"
#include <algorithm>

ServerConfig::ServerConfig() : _maxBodySize(1048576) {}//maxBodySize defaults to 1MB
ServerConfig::ServerConfig(const ServerConfig &other) { *this = other;}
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
	const LocationConfig*	best = NULL;
	size_t	bestLen = 0;

	for (size_t i = 0; i < _locations.size(); i++) //trasverse each one of the locations
	{
		const std::string& path = _locations[i].getPath();
		//		URI matches location path			no location was found OR a longer path was found
		if (uri.compare(0, path.size(), path) == 0 && (best == NULL || path.size() > bestLen))
		{
			best = &_locations[i];
			bestLen = path.size();
		}
	}
	return best;
}
std::string	ServerConfig::getRootFor(const LocationConfig& location)const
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