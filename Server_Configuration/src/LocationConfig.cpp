#include "../includes/LocationConfig.hpp"
#include <algorithm>

LocationConfig::LocationConfig() : _autoIndex(false), _redirectCode(0) {}
LocationConfig::LocationConfig(const LocationConfig& other)
	: _path(other._path),
	  _root(other._root),
	  _methods(other._methods),
	  _index(other._index),
	  _autoIndex(other._autoIndex),
	  _uploadDir(other._uploadDir),
	  _redirectCode(other._redirectCode),
	  _redirectTarget(other._redirectTarget),
	  _cgi(other._cgi)
{}
LocationConfig& LocationConfig::operator=(const LocationConfig& other)
{
	if (this != &other)
	{
		_path			= other._path;
		_root			= other._root;
		_methods		= other._methods;
		_index			= other._index;
		_autoIndex		= other._autoIndex;
		_uploadDir		= other._uploadDir;
		_redirectCode	= other._redirectCode;
		_redirectTarget	= other._redirectTarget;
		_cgi			= other._cgi;
	}
	return *this;
}
LocationConfig::~LocationConfig() {}

//helpers
bool LocationConfig::isMethodAllowed(const std::string& method)const
{
	return (std::find(_methods.begin(), _methods.end(), method) != _methods.end());
}

bool LocationConfig::hasRoot()const
{
	return (!_root.empty());
}

// getters
const std::string& LocationConfig::getPath()const {return _path;}
const std::string& LocationConfig::getRoot()const {return _root;}
const std::vector<std::string>& LocationConfig::getMethods()const {return _methods;}
const std::vector<std::string>& LocationConfig::getIndex()const {return _index;}
bool LocationConfig::hasAutoIndex()const {return _autoIndex;}
const std::string& LocationConfig::getUploadDir()const {return _uploadDir;}
int LocationConfig::getRedirectCode()const {return _redirectCode;}
const std::string& LocationConfig::getRedirectTarget()const {return _redirectTarget;}
const std::map<std::string, std::string>& LocationConfig::getCgi()const {return _cgi;}

//setters
void LocationConfig::setPath(const std::string& path) {_path = path;}
void LocationConfig::setRoot(const std::string& root) {_root = root;}
void LocationConfig::addMethod(const std::string& method) {_methods.push_back(method);}
void LocationConfig::addIndex(const std::string& file){_index.push_back(file);}
void LocationConfig::setAutoIndex(bool value) {_autoIndex = value;}
void LocationConfig::setUploadDir(const std::string& path) {_uploadDir = path;}
void LocationConfig::setRedirect(int code, const std::string& target)
{
	_redirectCode = code;
	_redirectTarget = target;
}
void LocationConfig::addCgi(const std::string& ext, const std::string& interpreter)
{
	_cgi[ext] = interpreter;
}