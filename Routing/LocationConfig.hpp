#ifndef LOCATIONCONFIG_HPP
#define LOCATIONCONFIG_HPP

#include <string>
#include <vector>
#include <map>

class LocationConfig{
private:

public:
	std::string						_path;
	std::string						_root;
	std::vector<std::string>		_methods;
	std::vector<std::string>		_index;
	bool							_autoIndex;
	std::string						_uploadDir;
	int								_redirectCode;
	std::string						_redirectTarget;
	std::map<
		std::string, std::string>	_cgi;

	LocationConfig() {}

	~LocationConfig() {}
};

#endif