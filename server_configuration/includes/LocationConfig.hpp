#ifndef LOCATIONCONFIG_HPP
#define LOCATIONCONFIG_HPP

#include <string>
#include <vector>
#include <map>

class LocationConfig{
public:
	LocationConfig();
	LocationConfig(const LocationConfig& other);
	LocationConfig& operator=(const LocationConfig& other);
	~LocationConfig();

	//helpers
	bool	isMethodAllowed(const std::string& method)const;
	bool	hasRoot()const;

	//getters
	const std::string&				getPath()const;
	const std::string&				getRoot()const;
	const std::vector<std::string>&	getMethods()const;
	const std::vector<std::string>&	getIndex()const;
	bool							hasAutoIndex()const; //default is FALSE.
	const std::string&				getUploadDir()const;
	int								getRedirectCode()const; //default is ZERO. I.e. if this is zero we have no error codes
	const std::string&				getRedirectTarget()const;
	const std::map<
		std::string, std::string>&	getCgi()const;

	//setters
	void	setPath(const std::string& path);
	void	setRoot(const std::string& root);
	void	addMethod(const std::string& method);
	void	addIndex(const std::string& file);
	void	setAutoIndex(bool value);
	void	setUploadDir(const std::string& path);
	void	setRedirect(int code, const std::string& target);
	void	addCgi(const std::string& ext, const std::string& interpreter);

private:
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
};

#endif