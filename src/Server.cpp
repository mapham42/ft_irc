#include "Server.hpp"
#include "Channel.hpp"
#include "Client.hpp"
#include "CommandHandler.hpp"
#include "utils.hpp"

#include <cctype>
#include <cstddef>
#include <csignal>
#include <cstring>
#include <set>
#include <stdexcept>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

volatile sig_atomic_t	Server::_signal_received = 0;

Server::Server(int port, const std::string &password)
	: _listen_fd(-1),
	  _port(port),
	  _password(password),
	  _is_running(true)
{
	initialize_listening_socket();
	std::signal(SIGPIPE, SIG_IGN);
	std::signal(SIGINT, Server::handle_shutdown_signal);
	std::signal(SIGTERM, Server::handle_shutdown_signal);
}

Server::~Server()
{
	std::map<int, Client *>::iterator			client_iterator;
	std::map<std::string, Channel *>::iterator	channel_iterator;

	client_iterator = _clients.begin();
	while (client_iterator != _clients.end())
	{
		close(client_iterator->first);
		delete client_iterator->second;
		++client_iterator;
	}
	_clients.clear();
	channel_iterator = _channels.begin();
	while (channel_iterator != _channels.end())
	{
		delete channel_iterator->second;
		++channel_iterator;
	}
	_channels.clear();
	close_listening_socket();
}

void	Server::handle_shutdown_signal(int signal_number)
{
	(void)signal_number;
	_signal_received = 1;
}

void	Server::initialize_listening_socket()
{
	create_listening_socket();
	configure_listening_socket();
	bind_listening_socket();
	start_listening();
	add_poll_fd(_listen_fd, POLLIN);
}

void	Server::create_listening_socket()
{
	_listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (_listen_fd < 0)
		throw std::runtime_error("socket() failed");
}

void	Server::configure_listening_socket()
{
	int	reuse_address;

	reuse_address = 1;
	if (setsockopt(_listen_fd, SOL_SOCKET, SO_REUSEADDR,
			&reuse_address, sizeof(reuse_address)) < 0)
	{
		close_listening_socket();
		throw std::runtime_error("setsockopt() failed");
	}
	if (!set_non_blocking(_listen_fd))
	{
		close_listening_socket();
		throw std::runtime_error("fcntl() failed");
	}
}

void	Server::bind_listening_socket()
{
	struct sockaddr_in	server_address;

	std::memset(&server_address, 0, sizeof(server_address));
	server_address.sin_family = AF_INET;
	server_address.sin_addr.s_addr = INADDR_ANY;
	server_address.sin_port = htons(static_cast<uint16_t>(_port));
	if (bind(_listen_fd,
			reinterpret_cast<struct sockaddr *>(&server_address),
			sizeof(server_address)) < 0)
	{
		close_listening_socket();
		throw std::runtime_error("bind() failed");
	}
}

void	Server::start_listening()
{
	if (listen(_listen_fd, SOMAXCONN) < 0)
	{
		close_listening_socket();
		throw std::runtime_error("listen() failed");
	}
}

void	Server::close_listening_socket()
{
	if (_listen_fd < 0)
		return;
	close(_listen_fd);
	_listen_fd = -1;
}

void	Server::add_poll_fd(int poll_fd, short events)
{
	struct pollfd	poll_entry;

	poll_entry.fd = poll_fd;
	poll_entry.events = events;
	poll_entry.revents = 0;
	_poll_fds.push_back(poll_entry);
}

void	Server::remove_poll_fd(int poll_fd)
{
	for (std::size_t i = 0; i < _poll_fds.size(); ++i)
	{
		if (_poll_fds[i].fd == poll_fd)
		{
			_poll_fds.erase(_poll_fds.begin()
				+ static_cast<std::ptrdiff_t>(i));
			return;
		}
	}
}

void	Server::update_poll_events(int poll_fd, short events)
{
	struct pollfd	*poll_entry;

	poll_entry = find_poll_fd(poll_fd);
	if (poll_entry != NULL)
		poll_entry->events = events;
}

struct pollfd	*Server::find_poll_fd(int poll_fd)
{
	for (std::size_t i = 0; i < _poll_fds.size(); ++i)
	{
		if (_poll_fds[i].fd == poll_fd)
			return &_poll_fds[i];
	}
	return NULL;
}

void	Server::run()
{
	std::vector<int>	ready_fds;
	std::vector<short>	ready_events;

	while (_is_running && !_signal_received)
	{
		if (_poll_fds.empty())
			break;
		if (poll(&_poll_fds[0], _poll_fds.size(), -1) < 0)
		{
			if (_signal_received)
				break;
			throw std::runtime_error("poll() failed");
		}
		collect_ready_events(ready_fds, ready_events);
		process_ready_events(ready_fds, ready_events);
	}
}

void	Server::collect_ready_events(std::vector<int> &ready_fds,
			std::vector<short> &ready_events) const
{
	ready_fds.clear();
	ready_events.clear();
	for (std::size_t i = 0; i < _poll_fds.size(); ++i)
	{
		if (_poll_fds[i].revents != 0)
		{
			ready_fds.push_back(_poll_fds[i].fd);
			ready_events.push_back(_poll_fds[i].revents);
		}
	}
}

void	Server::process_ready_events(const std::vector<int> &ready_fds,
			const std::vector<short> &ready_events)
{
	for (std::size_t i = 0; i < ready_fds.size(); ++i)
		process_ready_event(ready_fds[i], ready_events[i]);
}

void	Server::process_ready_event(int ready_fd, short returned_events)
{
	if (ready_fd == _listen_fd)
	{
		if (returned_events & POLLIN)
			accept_new_client();
		return;
	}
	if (returned_events & (POLLHUP | POLLERR | POLLNVAL))
	{
		disconnect_client(ready_fd);
		return;
	}
	if (returned_events & POLLIN)
		receive_client_data(ready_fd);
	if (returned_events & POLLOUT)
		send_queued_data(ready_fd);
}

void	Server::accept_new_client()
{
	struct sockaddr_in	client_address;
	socklen_t			address_length;
	int					client_fd;
	char				host[INET_ADDRSTRLEN];
	Client				*client;

	address_length = sizeof(client_address);
	std::memset(&client_address, 0, sizeof(client_address));
	client_fd = accept(_listen_fd,
			reinterpret_cast<struct sockaddr *>(&client_address),
			&address_length);
	if (client_fd < 0)
		return;
	if (!set_non_blocking(client_fd))
	{
		close(client_fd);
		return;
	}
	std::memset(host, 0, sizeof(host));
	if (inet_ntop(AF_INET, &client_address.sin_addr, host, sizeof(host)) == NULL)
	{
		close(client_fd);
		return;
	}	
	client = new Client(client_fd, host);
	_clients[client_fd] = client;
	add_poll_fd(client_fd, POLLIN);
}

void	Server::receive_client_data(int client_fd)
{
	std::map<int, Client *>::iterator	client_iterator;
	Client								*client;
	char								buffer[512];
	ssize_t								byte_count;

	client_iterator = _clients.find(client_fd);
	if (client_iterator == _clients.end())
		return;
	client = client_iterator->second;
	byte_count = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
	if (byte_count <= 0)
	{
		disconnect_client(client_fd);
		return;
	}
	buffer[byte_count] = '\0';
	client->append_received_data(std::string(buffer,
			static_cast<std::size_t>(byte_count)));
	process_received_commands(*client);
}

void	Server::send_queued_data(int client_fd)
{
	std::map<int, Client *>::iterator	client_iterator;
	Client								*client;
	ssize_t								byte_count;

	client_iterator = _clients.find(client_fd);
	if (client_iterator == _clients.end())
		return;
	client = client_iterator->second;
	if (client->get_output_buffer().empty())
	{
		update_poll_events(client_fd, POLLIN);
		return;
	}
	byte_count = send(client_fd, client->get_output_buffer().c_str(),
		client->get_output_buffer().size(), 0);
	if (byte_count <= 0)
	{
		disconnect_client(client_fd);
		return;
	}
	client->remove_sent_data(static_cast<std::size_t>(byte_count));
	if (client->get_output_buffer().empty())
		update_poll_events(client_fd, POLLIN);
	else
		update_poll_events(client_fd, POLLIN | POLLOUT);
}

void	Server::disconnect_client(int client_fd)
{
	std::map<int, Client *>::iterator	client_iterator;
	Client								*client;

	client_iterator = _clients.find(client_fd);
	if (client_iterator == _clients.end())
		return;
	client = client_iterator->second;
	if (client->is_registered())
		remove_client_from_channels(*client);
	destroy_client_connection(client_fd);
	remove_empty_channels();
}

void	Server::remove_client_from_channels(Client &client)
{
	std::map<std::string, Channel *>::iterator	channel_iterator;
	Channel										*channel;
	std::string									quit_message;
	int											client_fd;

	client_fd = client.get_fd();
	quit_message = ":" + client.get_nickname() + "!"
		+ client.get_username() + "@" + client.get_host()
		+ " QUIT :Connection closed";
	channel_iterator = _channels.begin();
	while (channel_iterator != _channels.end())
	{
		channel = channel_iterator->second;
		if (channel->contains_client(client_fd))
		{
			broadcast_channel_message(*channel, quit_message, client_fd);
			channel->remove_client(client_fd);
		}
		++channel_iterator;
	}
}

void	Server::destroy_client_connection(int client_fd)
{
	std::map<int, Client *>::iterator	client_iterator;

	client_iterator = _clients.find(client_fd);
	if (client_iterator == _clients.end())
		return;
	close(client_fd);
	remove_poll_fd(client_fd);
	delete client_iterator->second;
	_clients.erase(client_iterator);
}

void	Server::remove_empty_channels()
{
	std::map<std::string, Channel *>::iterator	channel_iterator;

	channel_iterator = _channels.begin();
	while (channel_iterator != _channels.end())
	{
		if (channel_iterator->second->get_client_fds().empty())
		{
			delete channel_iterator->second;
			_channels.erase(channel_iterator++);
		}
		else
			++channel_iterator;
	}
}

void	Server::process_received_commands(Client &client)
{
	std::string	&input_buffer = const_cast<std::string &>(client.get_input_buffer());
	std::size_t	line_end;
	std::string	command_line;
	int			client_fd;

	client_fd = client.get_fd();
	line_end = input_buffer.find("\r\n");
	while (line_end != std::string::npos)
	{
		command_line = input_buffer.substr(0, line_end);
		input_buffer.erase(0, line_end + 2);
		if (!command_line.empty())
		{
			parse_and_execute_command(client, command_line);
			if (_clients.find(client_fd) == _clients.end())
				return;
		}
		line_end = input_buffer.find("\r\n");
	}
	if (input_buffer.size() > 4096)
		input_buffer.clear();
}

void	Server::parse_and_execute_command(Client &client,
			const std::string &command_line)
{
	std::string					command_content;
	std::string					trailing_parameter;
	std::vector<std::string>	tokens;
	std::vector<std::string>	parameters;
	std::string					command_name;

	command_content = trim(command_line);
	if (command_content.empty())
		return;
	trailing_parameter = extract_trailing_parameter(command_content);
	tokens = split(command_content, ' ');
	if (tokens.empty())
		return;
	collect_command_parameters(tokens, parameters);
	command_name = tokens[0];
	convert_to_uppercase(command_name);
	CommandHandler::execute_command(*this, client, command_name,
		parameters, trailing_parameter);
}

std::string	Server::extract_trailing_parameter(
			std::string &command_content)
{
	std::size_t	trailing_position;
	std::string	trailing_parameter;

	trailing_position = command_content.find(" :");
	if (trailing_position == std::string::npos)
		return trailing_parameter;
	trailing_parameter = command_content.substr(trailing_position + 2);
	command_content = command_content.substr(0, trailing_position);
	return trailing_parameter;
}

void	Server::collect_command_parameters(
			const std::vector<std::string> &tokens,
			std::vector<std::string> &parameters)
{
	for (std::size_t i = 1; i < tokens.size(); ++i)
	{
		if (!tokens[i].empty())
			parameters.push_back(tokens[i]);
	}
}

void	Server::convert_to_uppercase(std::string &text)
{
	for (std::size_t i = 0; i < text.size(); ++i)
	{
		text[i] = static_cast<char>(
				std::toupper(static_cast<unsigned char>(text[i])));
	}
}

void	Server::complete_registration(Client &client)
{
	std::string	nickname;
	std::string	welcome_message;

	client.set_registered(true);
	nickname = client.get_nickname();
	welcome_message = nickname
		+ " :Welcome to the Internet Relay Network " + nickname
		+ "!" + client.get_username() + "@" + client.get_host();
	queue_message(client, ":ircserv 001 " + welcome_message);
	queue_message(client, ":ircserv 002 " + nickname
		+ " :Your host is ircserv, running version 1.0");
	queue_message(client, ":ircserv 003 " + nickname
		+ " :This server was created today");
	queue_message(client, ":ircserv 004 " + nickname
		+ " ircserv 1.0 o o");
	queue_message(client, ":ircserv 376 " + nickname
		+ " :End of /MOTD command.");
}

bool	Server::is_nickname_in_use(const std::string &nickname,
			int excluded_fd) const
{
	std::map<int, Client *>::const_iterator	client_iterator;

	client_iterator = _clients.begin();
	while (client_iterator != _clients.end())
	{
		if (client_iterator->first != excluded_fd
			&& client_iterator->second->has_nickname()
			&& client_iterator->second->get_nickname() == nickname)
			return true;
		++client_iterator;
	}
	return false;
}

Client	*Server::find_client_by_nickname(
			const std::string &nickname) const
{
	std::map<int, Client *>::const_iterator	client_iterator;

	client_iterator = _clients.begin();
	while (client_iterator != _clients.end())
	{
		if (client_iterator->second->has_nickname()
			&& client_iterator->second->get_nickname() == nickname)
			return client_iterator->second;
		++client_iterator;
	}
	return NULL;
}

Channel	*Server::find_channel(const std::string &channel_name) const
{
	std::map<std::string, Channel *>::const_iterator	channel_iterator;

	channel_iterator = _channels.find(channel_name);
	if (channel_iterator == _channels.end())
		return NULL;
	return channel_iterator->second;
}

Channel	*Server::get_or_create_channel(
			const std::string &channel_name)
{
	Channel	*channel;

	channel = find_channel(channel_name);
	if (channel == NULL)
	{
		channel = new Channel(channel_name);
		_channels[channel_name] = channel;
	}
	return channel;
}

void	Server::queue_client_message(int client_fd,
			const std::string &message)
{
	std::map<int, Client *>::iterator	client_iterator;

	client_iterator = _clients.find(client_fd);
	if (client_iterator == _clients.end())
		return;
	queue_message(*client_iterator->second, message);
}

void	Server::queue_message(Client &client,
			const std::string &message)
{
	std::string	payload;

	payload = message;
	if (payload.size() < 2
		|| payload.substr(payload.size() - 2) != "\r\n")
		payload += "\r\n";
	client.queue_outgoing_data(payload);
	update_poll_events(client.get_fd(), POLLIN | POLLOUT);
}

void	Server::broadcast_channel_message(Channel &channel,
			const std::string &message, int excluded_fd)
{
	const std::set<int>	&member_fds = channel.get_client_fds();

	for (std::set<int>::const_iterator member_iterator = member_fds.begin();
		member_iterator != member_fds.end(); ++member_iterator)
	{
		if (*member_iterator != excluded_fd)
			queue_client_message(*member_iterator, message);
	}
}

void	Server::broadcast_to_all_members(Channel &channel,
			const std::string &message)
{
	broadcast_channel_message(channel, message, -1);
}