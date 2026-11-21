
#include "EventLoop/EventLoop.hpp"

void ElentLoop::acceptSequential()
{
	while (true)
	{
		for (std::size_t i = 0; i < this->_network.getSockets().size(); i++)
		{
			// I take the socket
			this->_network.getSockets()[i].printAddres();
			int serverFd = this->_network.getSockets()[i].getFd();

			// Waiting for connections
			std::cout << "Waiting for connections..." << std::endl << std::endl ;
			acceptConnection(serverFd);
		}
	}
}

void ElentLoop::acceptConnection(int serverFd)
{
	int clientFd = accept(serverFd, NULL, NULL);
	if (clientFd == -1)
		throw std::runtime_error("Error accept");

	// Read sent client
	std::cout << "->We move on FD: " << clientFd << std::endl;
	std::cout << "->Read:" << std::endl << std::endl;
	readClient(clientFd);
};

void ElentLoop::readClient(int clientFd)
{
	char buffer[4096];
	ssize_t bytes = recv(clientFd, buffer, sizeof(buffer), 0);

	if (bytes > 0)
	{
		std::cout.write(buffer, bytes);
		std::cout << std::endl;
	}

	close(clientFd);
}