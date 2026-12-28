
#include "ListeningSocket.hpp"

ListeningSocket::ListeningSocket() : _config(), _fd(-1)
{
	memset(&this->_addr, 0, sizeof(this->_addr));
};

ListeningSocket::ListeningSocket(const _interfaceStruct& config) : _config(config), _fd(-1)
{
	memset(&this->_addr, 0, sizeof(this->_addr));
};

ListeningSocket::ListeningSocket(const ListeningSocket& other)
	: _config(other._config), _serverConfigs(other._serverConfigs),
	  _addr(other._addr), _fd(other._fd)
{
};

ListeningSocket& ListeningSocket::operator=(const ListeningSocket& other)
{
	if (this != &other)
	{
		_config = other._config;
		_serverConfigs = other._serverConfigs;
		_addr = other._addr;
		_fd = other._fd;
	}
	return (*this);
}

ListeningSocket::~ListeningSocket()
{};


void ListeningSocket::initialize()
{
	// Create only socket
    this->_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (this->_fd == -1)
		throw std::runtime_error("[ListeningSocket] Error creating socket");

	// Permitir reutilizar la dirección
	int opt = 1;
	if (setsockopt(this->_fd, SOL_SOCKET, SO_REUSEADDR,	&opt, sizeof(opt)) == -1)
		throw std::runtime_error("[ListeningSocket] Error setting SO_REUSEADDR");

	// Socket not blocking
	if (fcntl(this->_fd, F_SETFL, O_NONBLOCK) == -1)
		throw std::runtime_error("[ListeningSocket] Error setting non-blocking");

	// confguramos la ip:port
	if (!resolveIPv4(_config._host, _config._port, this->_addr))
		throw std::runtime_error("[ListeningSocket] Invalid IP address");

	// Asociar el socket a la IP y puerto
	if (bind(this->_fd, (sockaddr*)&this->_addr, sizeof(this->_addr)) == -1)
		throw std::runtime_error(std::string("[ListeningSocket] Error binding socket: ") + std::strerror(errno));

	// Colocar el socket a la escucha
	if (listen(this->_fd, SOMAXCONN) == -1)
		throw std::runtime_error("[ListeningSocket] Error listening socket");
}


int	ListeningSocket::getFd() const
{
	return (this->_fd);
}

void ListeningSocket::setServerConfig(const ServerConfig& config)
{
	_serverConfigs.clear();
	_serverConfigs.push_back(config);
};

const ServerConfig* ListeningSocket::getServerConfig() const
{
	if (_serverConfigs.empty())
		return (NULL);
	return (&_serverConfigs[0]);
};

void ListeningSocket::printAddres()
{
    std::cout << "ServerName: " << this->getServerConfig()->getName()
			<< " | curl http://" << ipToString(this->_addr.sin_addr) << ":"
			<< ntohs(this->_addr.sin_port)
            << "/" << std::endl;
}
