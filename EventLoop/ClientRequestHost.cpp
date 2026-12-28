#include "EventLoop/ClientRequest.hpp"
#include "Network/ListeningSocket/ListeningSocket.hpp"

// "Host: example.com:8080" -> "example.com"
static std::string hostName(const HttpRequest& request)
{
	const std::vector<Header>& headers = request.getHeaders();

	for (size_t i = 0; i < headers.size(); i++)
	{
		if (strCmpCaseInsensitive(headers[i].name, "host"))
			return (headers[i].value.substr(0, headers[i].value.find(':')));
	}
	return ("");
}

// The socket the client came in through; its first server is the
// default until the Host header is known.
void ClientRequest::setListener(const ListeningSocket* listener)
{
	_listener = listener;
	if (listener != NULL)
		_serverConfig = listener->getServerConfig();
}

// Virtual hosts: picks the server block of this socket whose
// server_name matches the Host header (default: the first one).
const ServerConfig& ClientRequest::selectServer(const ServerConfig& fallback)
{
	if (_listener == NULL)
		return (fallback);
	const ServerConfig* chosen = _listener->findServerConfig(hostName(_httpRequest));
	if (chosen == NULL)
		return (fallback);
	_serverConfig = chosen;
	return (*chosen);
}
