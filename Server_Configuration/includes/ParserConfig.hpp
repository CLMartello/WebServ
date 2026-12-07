#ifndef PARSERCONFIG_HPP
#define PARSERCONFIG_HPP

#include <vector>
#include <string>
#include "Token.hpp"
#include "ServerConfig.hpp"


class ParserConfig {
public:
	ParserConfig(const std::vector<Token>& tokens);
	ParserConfig(const ParserConfig& other);
	ParserConfig& operator=(const ParserConfig& other);
	~ParserConfig();

	std::vector<ServerConfig> parse();

private:
	std::vector<Token>	_tokens;
	size_t				_pos;

	//utils
	bool			isAtEnd()const;
	const Token&	current()const;
	void			expect(const std::string& txt);
	void			error(const std::string& msg, int line)const;

	//parse Server
	ServerConfig	parseServer();
	void			parseDirective(ServerConfig& server);
	void			parseListen(const std::vector<std::string>& args, int line, ServerConfig& server);
	void			parseRoot(const std::vector<std::string>& args, int line, ServerConfig& server);
	int				parsePort(const std::string& str, int line)const;
	void			parseServerName(const std::vector<std::string>& args, int line, ServerConfig& server);
	void			parseMaxBodySize(const std::vector<std::string>& args, int line, ServerConfig& server);
	void			parseErrorPage(const std::vector<std::string>& args, int line, ServerConfig& server);

	//parse Location
	LocationConfig	parseLocation();
	void			parseLocationDirective(LocationConfig&);
	void			parseLocRoot(std::vector<std::string>& args, int line, LocationConfig& loc);
	void			parseLocMethods(std::vector<std::string>& args, int line, LocationConfig& loc);
	void			parseLocIndex(std::vector<std::string>& args, int line, LocationConfig& loc);
	void			parseLocAutoIndex(std::vector<std::string>& args, int line, LocationConfig& loc);
	void			parseLocUploadDir(std::vector<std::string>& args, int line, LocationConfig& loc);
	void			parseLocReturn(std::vector<std::string>& args, int line, LocationConfig& loc);
	void			parseLocCgiExt(std::vector<std::string>& args, int line, LocationConfig& loc);
};

#endif