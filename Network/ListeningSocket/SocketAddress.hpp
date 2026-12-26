#ifndef SOCKETADDRESS_HPP
#define SOCKETADDRESS_HPP

#include <netinet/in.h>
#include <string>

// Fills <address> with host:port using getaddrinfo (IPv4 only).
bool		resolveIPv4(const std::string& host, int port, sockaddr_in& address);

// Dotted IPv4 string ("127.0.0.1") without inet_ntop.
std::string	ipToString(const in_addr& address);

#endif
