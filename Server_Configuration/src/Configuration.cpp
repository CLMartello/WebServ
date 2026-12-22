#include "../includes/Configuration.hpp"
#include <set>
#include <utility>

typedef std::pair<std::string, int>				HostPort;
typedef std::pair<std::string, HostPort>		ServerBinding;

static bool			isExecutableFile(const std::string& str);
static bool			isDirectory(const std::string& str);
static void			fail(const std::string& who, const std::string& msg);
static void			validateLocation(const ServerConfig& server, const LocationConfig& loc, const std::string& who);
static std::string	describe(const ServerConfig& server, size_t index);
static void			ValidateAcrossServers(const std::vector<ServerConfig>& servers);
static void			ValidateSingleServer(const ServerConfig& server, size_t index);
static void			validateAllServers(const std::vector<ServerConfig>& servers);

std::vector<ServerConfig>	getAllServers(const std::string& config_file)
{
	std::vector<Token> tokens = tokenize(readFile(config_file));
	ParserConfig parser(tokens);
	std::vector<ServerConfig> servers = parser.parse();
	validateAllServers(servers);
	return (servers);
}

static void	validateAllServers(const std::vector<ServerConfig>& servers)
{
	for (size_t i = 0; i < servers.size(); i++)
		ValidateSingleServer(servers[i], i);
	ValidateAcrossServers(servers);
}

static void	ValidateSingleServer(const ServerConfig& server, size_t index)
{
	const std::string who = describe(server, index);

	// listen repeated on the same server
	const std::vector<_interfaceStruct>& ifaces = server.getInterfaces();
	std::set<HostPort> seenIfaces;
	for (size_t i = 0; i < ifaces.size(); i++)
	{
		if (!seenIfaces.insert(HostPort(ifaces[i]._host, ifaces[i]._port)).second)
			fail(who, "duplicate listen on host:port");
	}

	// repeated location path
	const std::vector<LocationConfig>& locs = server.getLocations();
	std::set<std::string> seenLocations;
	for (size_t i = 0; i < locs.size(); i++)
	{
		if (!seenLocations.insert(locs[i].getPath()).second)
			fail(who, "duplicate location <" + locs[i].getPath() + ">");
		validateLocation(server, locs[i], who);
	}
}

static void	ValidateAcrossServers(const std::vector<ServerConfig>& servers)
{
	std::map<ServerBinding, size_t> seenBindings;

	for (size_t i = 0; i < servers.size(); i++)
	{
		const std::vector<_interfaceStruct>& ifaces = servers[i].getInterfaces();
		for (size_t k = 0; k < ifaces.size(); k++)
		{
			ServerBinding key(servers[i].getName(), HostPort(ifaces[k]._host, ifaces[k]._port));
			std::map<ServerBinding, size_t>::const_iterator it = seenBindings.find(key);
			if (it != seenBindings.end())
			{
				fail(describe(servers[i], i) + " and " + describe(servers[it->second], it->second),
					"same host:port pair and same _name");
			}
			seenBindings[key] = i;
		}
	}
}

static std::string describe(const ServerConfig& server, size_t index)
{
	std::ostringstream oss;
	oss << "server #" << (index + 1);
	if (!server.getName().empty())
		oss << " (" << server.getName() << ")";
	return oss.str();
}

static void validateLocation(const ServerConfig& server, const LocationConfig& loc, const std::string& who)
{
	const std::string where = who + " location <" + loc.getPath() + ">";

	if (loc.getPath().empty() || loc.getPath()[0] != '/')
		fail(where, "path must start with '/'");
	if (loc.getRedirectCode() != 0)
		return;
	if (loc.getMethods().empty())
		fail(where, "no allowed methods (useless)");

	const std::string& root = server.getRootFor(loc);
	if (root.empty())
		fail(where, "no root");
	if (!isDirectory(root))
		fail(where, "root <" + root + "> is not a directory");
	if (!loc.getUploadDir().empty() && !isDirectory(loc.getUploadDir()))
		fail(where, "upload_dir <" + loc.getUploadDir() + "> is not a directory");

	const std::map<std::string, std::string>& cgi = loc.getCgi();
	for (std::map<std::string, std::string>::const_iterator it = cgi.begin(); it != cgi.end(); ++it)
	{
		if (!isExecutableFile(it->second))
			fail(where, "cgi executable <" + it->second + "> is not an executable file");
	}
}

static void fail(const std::string& who, const std::string& msg)
{
	throw std::runtime_error(who + ": " + msg);
}

static bool	isDirectory(const std::string& str)
{
	struct stat st;
	return (stat(str.c_str(), &st) == 0 &&
			S_ISDIR(st.st_mode));
}

static bool	isExecutableFile(const std::string& str)
{
	struct stat st;
	return (stat(str.c_str(), &st) == 0 &&
			S_ISREG(st.st_mode) &&
			access(str.c_str(), X_OK) == 0);
}
