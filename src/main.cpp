#include "Server.hpp"

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

static bool	parse_valid_port(const std::string &port_argument,
				int &parsed_port)
{
	if (port_argument.empty())
		return false;
	for (std::size_t i = 0; i < port_argument.size(); ++i)
	{
		if (port_argument[i] < '0' || port_argument[i] > '9')
			return false;
	}
	parsed_port = std::atoi(port_argument.c_str());
	return parsed_port > 0 && parsed_port <= 65535;
}

int	main(int argc, char **argv)
{
	int	server_port;

	if (argc != 3)
	{
		std::cerr << "Usage: " << argv[0]
			<< " <port> <password>" << std::endl;
		return 1;
	}
	server_port = 0;
	if (!parse_valid_port(argv[1], server_port))
	{
		std::cerr << "Error: invalid port" << std::endl;
		return 1;
	}
	try
	{
		Server server(server_port, argv[2]);

		server.run();
	}
	catch (const std::exception &exception)
	{
		std::cerr << "Error: " << exception.what() << std::endl;
		return 1;
	}
	return 0;
}