#ifndef PARSERCONFIG_HPP
#define PARSERCONFIG_HPP

#include <vector>
#include <string>
#include "Token.hpp"
#include "ServerConfig.hpp"


class ParserConfig {
public:
	ParserConfig();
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
	void			collectDirective(Token& name, std::vector<std::string>& args);

	//parse Server
	ServerConfig	parseServer();
	void			parseDirective(ServerConfig& server, bool& hasMaxBodySize);
	void			parseListen(const std::vector<std::string>& args, int line, ServerConfig& server);
	void			parseRoot(const std::vector<std::string>& args, int line, ServerConfig& server);
	int				parsePort(const std::string& str, int line)const;
	void			parseServerName(const std::vector<std::string>& args, int line, ServerConfig& server);
	void			parseMaxBodySize(const std::vector<std::string>& args, int line, ServerConfig& server, bool& hasMaxBodySize);
	void			parseErrorPage(const std::vector<std::string>& args, int line, ServerConfig& server);

	//parse Location
	LocationConfig	parseLocation();
	void			parseLocationDirective(LocationConfig& loc);
	void			parseLocRoot(const std::vector<std::string>& args, int line, LocationConfig& loc);
	void			parseLocMethods(const std::vector<std::string>& args, int line, LocationConfig& loc);
	void			parseLocIndex(const std::vector<std::string>& args, int line, LocationConfig& loc);
	void			parseLocAutoIndex(const std::vector<std::string>& args, int line, LocationConfig& loc);
	void			parseLocUploadDir(const std::vector<std::string>& args, int line, LocationConfig& loc);
	void			parseLocReturn(const std::vector<std::string>& args, int line, LocationConfig& loc);
	void			parseLocCgiExt(const std::vector<std::string>& args, int line, LocationConfig& loc);
};

#endif