#ifndef SERVERCONFIG_HPP
#define SERVERCONFIG_HPP

#include <string>
#include <vector>
#include <map>
#include <cstddef>
#include "LocationConfig.hpp"

struct _interfaceStruct
{
	std::string	_host;
	int			_port;
};

class ServerConfig {
public:
	ServerConfig();
	ServerConfig(const ServerConfig &other);
	ServerConfig& operator=(const ServerConfig &other);
	~ServerConfig();

	//helpers
	const LocationConfig*	findLocation(const std::string& uri)const;
	const std::string&		getRootFor(const LocationConfig& location)const;

	//getters
	const std::vector<_interfaceStruct>&	getInterfaces()const;
	const std::string&						getRoot()const;
	const std::string&						getName()const;
	size_t									getMaxBodySize()const;
	const std::map<int, std::string>&		getErrorPages()const;
	const std::vector<LocationConfig>&		getLocations()const;

	//setters
	void	addInterface(const std::string& host, int port);
	void	setRoot(const std::string& root);
	void	setName(const std::string& name);
	void	setMaxBodySize(size_t bytes);
	void	addErrorPage(int code, const std::string& path);
	void	addLocation(const LocationConfig& location);
	void	applyLocationRootDefaults();

private:
	std::vector<_interfaceStruct>	_interfaces;
	std::string						_root;
	std::string						_name;
	size_t							_maxBodySize;
	std::map<int, std::string>		_errorPages;
	std::vector<LocationConfig>		_locations;
};


#endif