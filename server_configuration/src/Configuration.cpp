#include "../includes/Configuration.hpp"

static bool	isExecutableFile(const std::string& str);
static bool	isDirectory(const std::string& str);
static void fail(const std::string who, const std::string msg);
static void validateLocation(const ServerConfig& server, const LocationConfig& loc, const std::string who);
static const std::string describe(const ServerConfig& server, size_t index);
static void	ValidateAcrossServers(const std::vector<ServerConfig>& servers);
static void	ValidateSingleServer(const ServerConfig& server, size_t index);
static void	validateAllServers(const std::vector<ServerConfig>& servers);

std::vector<ServerConfig>	getAllServers(const std::string& config_file)
{
	std::vector<Token> tokens = tokenize(readFile(config_file));
	Parser parser(tokens);
	std::vector<ServerConfig> servers = parser.parse();
	std::cout << "SERVER ROOT: " << servers[0].getRoot() << std::endl;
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
	for (size_t i = 0; i < ifaces.size(); i++)
	{
		for (size_t j = i + 1; j < ifaces.size(); j++)
		{
			if (ifaces[i]._host == ifaces[j]._host && ifaces[i]._port == ifaces[j]._port)
				fail(who, "duplicate listen on host:port");
		}
	}

	// repeated location path
	const std::vector<LocationConfig>& loc = server.getLocations();
	for (size_t i = 0; i < loc.size(); i++)
	{
		for (size_t j = i + 1; j < loc.size(); j++)
		{
			if (loc[i].getPath() == loc[j].getPath())
				fail(who, "duplicate location <" + loc[j].getPath() + ">");
		}
	}

	for (size_t i = 0; i < loc.size(); i++)
		validateLocation(server, loc[i], who);
}

static void	ValidateAcrossServers(const std::vector<ServerConfig>& servers)
{
	for (size_t i = 0; i < servers.size(); i++)
	{
		for (size_t j = i + 1; j < servers.size(); j++)
		{
			if (servers[i].getName() != servers[j].getName())
				continue;
			const std::vector<_interfaceStruct>& ifaces_i = servers[i].getInterfaces();
			const std::vector<_interfaceStruct>& ifaces_j = servers[j].getInterfaces();
			for (size_t k = 0; k < ifaces_i.size(); k++)
			{
				for (size_t z = 0; z < ifaces_j.size(); z++)
				{
					if (ifaces_i[k]._host == ifaces_j[z]._host && ifaces_i[k]._port == ifaces_j[z]._port)
						fail(describe(servers[j], j) + " and " + describe(servers[i], i), "same host:port pair and same _name");
				}
			}
		}
	}
}

static const std::string describe(const ServerConfig& server, size_t index)
{
	std::ostringstream oss;
	oss << "server #" << (index + 1);
	if (!server.getName().empty())
		oss << " (" << server.getName() << ")";
	return oss.str();
}

static void validateLocation(const ServerConfig& server, const LocationConfig& loc, const std::string who)
{
	const std::string where = who + " location <" + loc.getPath() + ">";

	if (loc.getPath().empty() || loc.getPath()[0] != '/')
		fail (where, "path must start with '/'");
	if (loc.getRedirectCode() != 0)
		return;
	if (loc.getMethods().empty())
		fail(where, "no allowed methods (useless)");

	const std::string root = server.getRootFor(loc);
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

static void fail(const std::string who, const std::string msg)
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