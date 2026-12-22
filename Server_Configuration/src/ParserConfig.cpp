#include "../includes/ParserConfig.hpp"
#include <limits>

static bool parseStrictSizeT(const std::string& str, size_t maxVal, size_t& out)
{
	if (str.empty())
		return false;

	size_t val = 0;
	for (size_t i = 0; i < str.size(); ++i)
	{
		if (str[i] < '0' || str[i] > '9')
			return false;
		size_t digit = static_cast<size_t>(str[i] - '0');
		if (digit > maxVal || val > (maxVal - digit) / 10)
			return false;
		val = val * 10 + digit;
	}
	out = val;
	return true;
}

//Constructors and Destructor
ParserConfig::ParserConfig() : _tokens(), _pos(0) {}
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

	const Token& curr = current();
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

void	ParserConfig::collectDirective(Token& name, std::vector<std::string>& args)
{
	name = current();
	if (name.text == "{" || name.text == "}" || name.text == ";")
		error("Unexpected <" + name.text + ">", name.line);
	_pos++;

	args.clear();
	while (!isAtEnd() && current().text != ";")
	{
		if (current().text == "{" || current().text == "}")
			error("Missing ';' after directive <" + name.text + ">", name.line);
		args.push_back(current().text);
		_pos++;
	}
	expect(";");
}

// parse Server
ServerConfig	ParserConfig::parseServer()
{
	ServerConfig	server;
	bool			hasMaxBodySize = false;
	int				startLine = _tokens[_pos - 1].line;

	while (!isAtEnd() && current().text != "}")
	{
		if (current().text == "location")
			server.addLocation(parseLocation());
		else
			parseDirective(server, hasMaxBodySize);
	}
	expect("}");

	if (server.getInterfaces().empty())
		error("Server has no 'listen' diretive", startLine);
	server.applyLocationRootDefaults();
	return server;
}

void	ParserConfig::parseDirective(ServerConfig& server, bool& hasMaxBodySize)
{
	Token						name;
	std::vector<std::string>	args;

	collectDirective(name, args);

	if (name.text == "listen")
		parseListen(args, name.line, server);
	else if (name.text == "root")
		parseRoot(args, name.line, server);
	else if (name.text == "server_name")
		parseServerName(args, name.line, server);
	else if (name.text == "client_max_body_size")
		parseMaxBodySize(args, name.line, server, hasMaxBodySize);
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

	if (colon == std::string::npos)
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
	size_t port = 0;
	if (!parseStrictSizeT(str, 65535, port) || port < 1)
		error("Invalid port <" + str + ">", line);
	return static_cast<int>(port);
}

void	ParserConfig::parseServerName(const std::vector<std::string>& args, int line, ServerConfig& server)
{
	if (args.size() != 1)
		error("'server_name' takes exactly one value", line);
	if (!server.getName().empty())
		error("Duplicate 'server_name'", line);
	server.setName(args[0]);
}

void	ParserConfig::parseMaxBodySize(const std::vector<std::string>& args, int line, ServerConfig& server, bool& hasMaxBodySize)
{
	if (args.size() != 1)
		error("'client_max_body_size' takes exactly one value", line);
	if (hasMaxBodySize)
		error("Duplicate 'client_max_body_size'", line);

	const std::string& raw = args[0];
	size_t multiplier = 1;
	char unit = raw[raw.size() - 1];

	if (unit == 'k' || unit == 'K')
		multiplier = 1024UL;
	else if (unit == 'm' || unit == 'M')
		multiplier = 1024UL * 1024UL;
	else if (unit == 'g' || unit == 'G')
		multiplier = 1024UL * 1024UL * 1024UL;
	else if (unit < '0' || unit > '9')
		error("'client_max_body_size' needs a size unit (K, M or G). <Blank> for bytes.", line);

	std::string numStr = (multiplier != 1) ? raw.substr(0, raw.size() - 1) : raw;
	size_t maxAllowed = std::numeric_limits<size_t>::max() / multiplier;
	size_t value = 0;
	if (!parseStrictSizeT(numStr, maxAllowed, value))
		error("Invalid client_max_body_size <" + raw + ">", line);

	server.setMaxBodySize(value * multiplier);
	hasMaxBodySize = true;
}

void	ParserConfig::parseErrorPage(const std::vector<std::string>& args, int line, ServerConfig& server)
{
	if (args.size() != 2)
		error("'error_page' needs a code and a path", line);
	size_t code = 0;
	if (!parseStrictSizeT(args[0], 599, code) || code < 400)
		error("Invalid error code. Needs to be either 4xx or 5xx", line);
	server.addErrorPage(static_cast<int>(code), args[1]);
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
	Token						name;
	std::vector<std::string>	args;

	collectDirective(name, args);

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
		error("Unknown location directive <" + name.text + ">", name.line);
}

void	ParserConfig::parseLocRoot(const std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.size() != 1)
		error("Directive <root> takes exactly one value", line);
	loc.setRoot(args[0]);
}

void	ParserConfig::parseLocMethods(const std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.empty())
		error("'methods' needs at least one value", line);
	if (!loc.getMethods().empty())
		error("Duplicate 'methods' directive", line);
	for (size_t i = 0; i < args.size(); i++)
	{
		if (args[i] != "GET" && args[i] != "POST" && args[i] != "DELETE")
			error("Unsupported method <" + args[i] + ">", line);
		if (loc.isMethodAllowed(args[i]))
			error("Duplicate method <" + args[i] + ">", line);
		loc.addMethod(args[i]);
	}
}

void	ParserConfig::parseLocIndex(const std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.empty())
		error("'index' needs at least one file", line);
	for (size_t i = 0; i < args.size(); i++)
		loc.addIndex(args[i]);
}

void	ParserConfig::parseLocAutoIndex(const std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.size() != 1 || (args[0] != "on" && args[0] != "ON" && args[0] != "off" && args[0] != "OFF"))
		error("AutoIndex must be either 'on' or 'off'", line);
	loc.setAutoIndex(args[0] == "on" || args[0] == "ON");
}

void	ParserConfig::parseLocUploadDir(const std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.size() != 1)
		error("'upload_dir' takes exactly one value", line);
	loc.setUploadDir(args[0]);
}

void	ParserConfig::parseLocReturn(const std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.size() != 2)
		error("'return' needs a code and a target, in that order", line);
	size_t code = 0;
	if (!parseStrictSizeT(args[0], 399, code) || code < 300)
		error("Return code must be 3xx, got " + args[0], line);
	loc.setRedirect(static_cast<int>(code), args[1]);
}

void	ParserConfig::parseLocCgiExt(const std::vector<std::string>& args, int line, LocationConfig& loc)
{
	if (args.size() != 2)
		error("'cgi_ext' needs an extension and an interpreter", line);
	if (args[0].size() < 2 || args[0][0] != '.')
		error("CGI extension must start with '.' followed by a name. Got <" + args[0] + ">", line);
	loc.addCgi(args[0], args[1]);
}
