#ifndef PARSER_HPP
#define PARSER_HPP

#include <vector>
#include <string>
#include "Tokenizer.hpp"
#include "ServerConfig.hpp"

class Parser {
public:
	Parser(const std::vector<Token>& tokens);
	Parser(const Parser& other);
	Parser& operator=(const Parser& other);
	~Parser();

	std::vector<ServerConfig> parse();

private:
	std::vector<Token>	_tokens;
	size_t				_pos;

	bool			isAtEnd()const;
	const Token&	current()const;
	void			expect(const std::string& txt);
	void			error(const std::string& msg, int line)const;
	ServerConfig	parseServer();
	void			parseDiretive(ServerConfig& server);
	void			parseListen(const std::vector<std::string>& args, int line, ServerConfig& server);
	void			parseRoot(const std::vector<std::string>& args, int line, ServerConfig& server);
	int				parsePort(const std::string& str, int line)const;
};

#endif