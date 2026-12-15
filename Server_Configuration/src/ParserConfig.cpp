#include "../includes/ParserConfig.hpp"
#include <cstdlib>

// little helper because... C++98
static int stoi(const std::string& s)
{
	int i;
	std::stringstream(s) >> i;
	return i;
}

//Constructors and Destructor
ParserConfig::ParserConfig(const std::vector<Token>& tokens) : _tokens(tokens), _pos(0) {}
ParserConfig::ParserConfig(const ParserConfig& other) : _tokens(other._tokens), _pos(other._pos) {}
ParserConfig& ParserConfig::operator=(const ParserConfig& other)
{
	if (this != &other)
	{
		_tokens = other._tokens;
		_pos = other._pos;
	}
	return *this;
}
ParserConfig::~ParserConfig() {}

// only public function. It starts the whole parsing process
std::vector<ServerConfig> ParserConfig::parse()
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

// utils
bool			ParserConfig::isAtEnd()const {return (_pos >= _tokens.size());}
const Token&	ParserConfig::current()const {return (_tokens[_pos]);}

void	ParserConfig::expect(const std::string& txt)
{
	if (isAtEnd())
		throw std::runtime_error("Unexpected end of file. Expected <" + txt + ">");

	Token curr = current();
	if (curr.text != txt)
		error("Expected <" + txt + "> but found <" + curr.text + ">", curr.line);

	_pos++;
}

void	ParserConfig::error(const std::string& msg, int line)const
{
	std::ostringstream oss;
	oss << "line: " << line << ": " << msg;
	throw std::runtime_error(oss.str());
}

// parse Server
ServerConfig	ParserConfig::parseServer()
{
	ServerConfig server;
	int startLine = _tokens[_pos - 1].line; //line that belongs to the previous token, because this is the line we know we found our last valid token

	while (!isAtEnd() && current().text != "}")
	{
		if (current().text == "location")
			server.addLocation(parseLocation());
		else
			parseDirective(server);
	}
	expect("}");

	if (server.getInterfaces().empty())
		error("Server has no 'listen' diretive", startLine);
	server.applyLocationRootDefaults();
	return server;
}
void	ParserConfig::parseDirective(ServerConfig& server)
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
	else if (name.text == "server_name")
		parseServerName(args, name.line, server);
	else if (name.text == "client_max_body_size")
		parseMaxBodySize(args, name.line, server);
	else if (name.text == "error_page")
		parseErrorPage(args, name.line, server);
	else
		error("Unknown directive <" + name.text + ">", name.line);
}
void	ParserConfig::parseListen(const std::vector<std::string>& args, int line, ServerConfig& server)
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
void	ParserConfig::parseRoot(const std::vector<std::string>& args, int line, ServerConfig& server)
{
	if (args.size() != 1)
		error("'root' directive takes exactly one value", line);
	if (!server.getRoot().empty())
		error("duplicate root", line);
	server.setRoot(args[0]);
}
int	ParserConfig::parsePort(const std::string& str, int line)const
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

void	ParserConfig::parseServerName(const std::vector<std::string>& args, int line, ServerConfig& server)
{
	if (args.size() != 1)
		error("'server_name' takes exactly one value", line);
	if (!server.getName().empty())
		error("Duplicate 'server_name'", line);
	server.setName(args[0]);
}
void	ParserConfig::parseMaxBodySize(const std::vector<std::string>& args, int line, ServerConfig& server)
{
	if (args.size() != 1)
		error("'client_max_body_size' takes exactly one value", line);

	std::string str = args[0];
	size_t multiplier = 1;
	char unit = str[str.size() - 1];

	if (unit == 'k' || unit == 'K')
		multiplier = 1024;
	else if (unit == 'm' || unit == 'M')
		multiplier = 1024 * 1024;
	else if (unit == 'g' || unit == 'G')
		multiplier = 1024 * 1024 * 1024;
	else if (unit < '0' || unit > '9')
		error("'client_max_body_size' needs a size unit (K, M or G). <Blank> for bytes.", line);

	if (multiplier != 1)
		str = str.substr(0, str.size() - 1);

	if (str.empty() || str.size() > 8)
		error("Invalid client_max_body_size " + args[0], line);
	for (size_t i = 0; i < str.size(); i++)
	{
		if (str[i] < '0' || str[i] > '9')
			error("Invalid client_max_body_size " + args[0], line);
	}

	size_t value = std::strtoul(str.c_str(), NULL, 10);
	server.setMaxBodySize(value * multiplier);
}
void	ParserConfig::parseErrorPage(const std::vector<std::string>& args, int line, ServerConfig& server)
{
	if (args.size() != 2)
		error("'error_page' needs a code and a path", line);
	for (size_t i = 0; i < args[0].size(); i++)
	{
		if (args[0][i] < '0' || args[0][i] > '9')
			error("Invalid error code. Needs to be either 4xx or 5xx", line);
	}
	int code = stoi(args[0]);
	if (code < 400 || code > 599)
		error("Invalid error code. Needs to be either 4xx or 5xx", line);
	server.addErrorPage(code, args[1]);
}

// parse Location
LocationConfig	ParserConfig::parseLocation()
{
	LocationConfig loc;
	int line = current().line;

	expect("location");
	if (isAtEnd() || current().text == "{" || current().text == "}" || current().text == ";")
		error("'location' needs a path", line);
	loc.setPath(current().text);
	_pos++;
	expect("{");

	while (!isAtEnd() && current().text != "}")
		parseLocationDirective(loc);
	expect("}");
	return loc;
}

void	ParserConfig::parseLocationDirective(LocationConfig& loc)
{
	Token name = current();
	if (name.text == "{" || name.text == "}" || name.text == ";")
		error ("Unexpected <" + name.text + ">", name.line);
	_pos++;

	std::vector<std::string> args;
	while (!isAtEnd() && current().text != ";")
	{
		if (current().text == "{" || current().text == "}")
			error("Unexpected <" + current().text + ">", current().line);
		args.push_back(current().text);
		_pos++;
	}
	expect(";");

	if (name.text == "root")
		parseLocRoot(args, name.line, loc);
	else if (name.text == "methods")
		parseLocMethods(args, name.line, loc);
	else if (name.text == "index")
		parseLocIndex(args, name.line, loc);
	else if (name.text == "autoIndex" || name.text == "autoindex")
		parseLocAutoIndex(args, name.line, loc);
	else if (name.text == "upload_dir")
		parseLocUploadDir(args, name.line, loc);
	else if (name.text == "return")
		parseLocReturn(args, name.line, loc);
	else if (name.text == "cgi_ext")
		parseLocCgiExt(args, name.line, loc);
	else
		error("Unknown location directive < " + name.text + " >", name.line);
}

void	ParserConfig::parseLocRoot(std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.size() != 1)
		error("Directive <root> takes exactly one value", line);
	loc.setRoot(args[0]);
}
void	ParserConfig::parseLocMethods(std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.empty())
		error("'methods' needs at least one value", line);
	for (size_t i = 0; i < args.size(); i++)
	{
		if (args[i] != "GET" && args[i] != "POST" && args[i] != "DELETE")
			error("Unsupported method <" + args[i] + ">", line);
		loc.addMethod(args[i]);
	}
}
void	ParserConfig::parseLocIndex(std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.empty())
		error("'index' needs at least one file", line);
	for (size_t i = 0; i < args.size(); i++)
		loc.addIndex(args[i]);
}
void	ParserConfig::parseLocAutoIndex(std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.size() != 1 || (args[0] != "on" && args[0] != "ON" && args[0] != "off" && args[0] != "OFF"))
		error("AutoIndex must be either 'on' or 'off'", line);
	loc.setAutoIndex(args[0] == "on" || args[0] == "ON");
}
void	ParserConfig::parseLocUploadDir(std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.size() != 1)
		error("'upload_dir' takes exactly one value", line);
	loc.setUploadDir(args[0]);
}
void	ParserConfig::parseLocReturn(std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.size() != 2)
		error("'return' needs a code and a target, in that order", line);
	int code = stoi(args[0]);
	if (code < 300 || code > 399)
		error("Return code must be 3xx, got " + args[0], line);
	loc.setRedirect(code, args[1]);
}
void	ParserConfig::parseLocCgiExt(std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.size() != 2)
		error("'cgi_ext' needs an extension and an interpreter", line);
	if (args[0][0] != '.')
		error("CGI extension must start with '.'. Got <" + args[0] + ">", line);
	loc.addCgi(args[0], args[1]);
}