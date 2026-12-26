#include "SocketAddress.hpp"
#include <netdb.h>
#include <sys/socket.h>
#include <cstring>
#include <sstream>

bool	resolveIPv4(const std::string& host, int port, sockaddr_in& address)
{
	addrinfo	hints;
	addrinfo*	result = NULL;

	std::memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	if (getaddrinfo(host.c_str(), NULL, &hints, &result) != 0 || result == NULL)
		return (false);
	std::memcpy(&address, result->ai_addr, sizeof(address));
	freeaddrinfo(result);
	address.sin_family = AF_INET;
	address.sin_port = htons(port);
	return (true);
}

std::string	ipToString(const in_addr& address)
{
	unsigned long		ip = ntohl(address.s_addr);
	std::ostringstream	oss;

	oss << ((ip >> 24) & 0xFF) << '.' << ((ip >> 16) & 0xFF) << '.'
		<< ((ip >> 8) & 0xFF) << '.' << (ip & 0xFF);
	return (oss.str());
}
