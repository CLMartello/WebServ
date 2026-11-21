#include "../includes/LocationConfig.hpp"

LocationConfig::LocationConfig()
	: _autoIndex(false), _redirectCode(0)
{};

LocationConfig::LocationConfig(const LocationConfig& other)
	: _path(other._path), _root(other._root), _methods(other._methods),
	  _index(other._index), _autoIndex(other._autoIndex),
	  _uploadDir(other._uploadDir), _redirectCode(other._redirectCode),
	  _redirectTarget(other._redirectTarget), _cgi(other._cgi)
{};

LocationConfig& LocationConfig::operator=(const LocationConfig& other)
{
	if (this != &other)
	{
		_path = other._path;
		_root = other._root;
		_methods = other._methods;
		_index = other._index;
		_autoIndex = other._autoIndex;
		_uploadDir = other._uploadDir;
		_redirectCode = other._redirectCode;
		_redirectTarget = other._redirectTarget;
		_cgi = other._cgi;
	}
	return (*this);
}

LocationConfig::~LocationConfig()
{};
