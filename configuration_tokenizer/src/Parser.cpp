#include "../includes/Parser.hpp"

static int stoi(const std::string& s);

Parser::Parser(const std::vector<Token>& tokens) : _tokens(tokens), _pos(0) {}
Parser::Parser(const Parser& other) : _tokens(other._tokens), _pos(other._pos) {}
Parser& Parser::operator=(const Parser& other)
{
	if (this != &other)
	{
		_tokens = other._tokens;
		_pos = other._pos;
	}
	return *this;
}
Parser::~Parser() {}

std::vector<ServerConfig> Parser::parse()
{
	std::vector<ServerConfig> servers;

	while (!isAtEnd())
	{
		expect("server");
		expect("{");
		servers.push_back(parseServer());
	}
	if (servers.empty())
		throw std::runtime_error("No server block found");
	return servers;
}

bool			Parser::isAtEnd()const {return (_pos >= _tokens.size());}
const Token&	Parser::current()const {return (_tokens[_pos]);}

void	Parser::expect(const std::string& txt)
{
	if (isAtEnd())
		throw std::runtime_error("Unexpected end of file. Expected <" + txt + ">");

	Token curr = current();
	if (curr.text != txt)
		error("Expected <" + txt + "> but found <" + curr.text + ">", curr.line);

	_pos++;
}

void	Parser::error(const std::string& msg, int line)const
{
	std::ostringstream oss;
	oss << "line: " << line << ": " << msg;
	throw std::runtime_error(oss.str());
}

ServerConfig	Parser::parseServer()
{
	ServerConfig server;
	int startLine = _tokens[_pos - 1].line; //line that belongs to the previous token, because this is the line we know we found our last valid token

	while (!isAtEnd() && current().text != "}")
		parseDiretive(server);
	expect("}");

	if (server.getInterfaces().empty())
		error("Server has no 'listen' diretive", startLine);
	return server;
}
void	Parser::parseDiretive(ServerConfig& server)
{
	Token name = current();
	_pos++;

	std::vector<std::string> args;
	while (!isAtEnd() && current().text != ";") //trasverse the whole token vector
	{
		if (current().text == "{" || current().text == "}") //use "current()" instead of "name" to verify what comes after the "name" token
			error("Missing ';' after diretive <" + name.text + ">", name.line);
		args.push_back(current().text); //build the args vector
		_pos++;
	}
	expect(";");

	if (name.text == "listen")
		parseListen(args, name.line, server);
	else if (name.text == "root")
		parseRoot(args, name.line, server);
	else
		error("Unknown directive <" + name.text + ">", name.line);
}
void	Parser::parseListen(const std::vector<std::string>& args, int line, ServerConfig& server)
{
	if (args.size() != 1)
		error("'listen' directive takes exactly one value", line);

	const std::string& value = args[0];
	size_t colon = value.find(":");

	if (colon == std::string::npos) //if we do not find a colon, then we have a standard interface
		server.addInterface("0.0.0.0", parsePort(value, line));
	else
	{
		std::string host = value.substr(0, colon);
		if (host.empty())
			error("Empty host in <" + value + ">", line);
		int port = parsePort(value.substr(colon + 1), line);
		server.addInterface(host, port);
	}
}
void	Parser::parseRoot(const std::vector<std::string>& args, int line, ServerConfig& server)
{
	if (args.size() != 1)
		error("'root' directive takes exactly one value", line);
	server.setRoot(args[0]);
}
int	Parser::parsePort(const std::string& str, int line)const
{
	if (str.empty() || str.size() > 5)
		error("Invalid port <" + str + ">", line);

	for (size_t i = 0; i < str.size(); i++)
	{
		if (str[i] < '0' || str[i] > '9')
			error("Invalid port " + str + ">", line);
	}

	int port = stoi(str.c_str());
	if (port < 1 || port > 65535)
		error("Port out of range: " + str, line);
	return port;
}

static int stoi(const std::string& s)
{
	int i;
	std::stringstream(s) >> i;
	return i;
}