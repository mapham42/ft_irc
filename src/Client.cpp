#include "Client.hpp"

Client::Client()
	: _fd(-1),
	  _is_registered(false),
	  _is_password_valid(false)
{
}

Client::Client(int fd, const std::string &host)
	: _fd(fd),
	  _host(host),
	  _is_registered(false),
	  _is_password_valid(false)
{
}

Client::Client(const Client &other)
{
	*this = other;
}

Client	&Client::operator=(const Client &other)
{
	if (this == &other)
		return *this;
	_fd = other._fd;
	_host = other._host;
	_nickname = other._nickname;
	_username = other._username;
	_realname = other._realname;
	_input_buffer = other._input_buffer;
	_output_buffer = other._output_buffer;
	_is_registered = other._is_registered;
	_is_password_valid = other._is_password_valid;
	return *this;
}

Client::~Client()
{
}

int	Client::get_fd() const
{
	return _fd;
}

const std::string	&Client::get_host() const
{
	return _host;
}

const std::string	&Client::get_nickname() const
{
	return _nickname;
}

const std::string	&Client::get_username() const
{
	return _username;
}

const std::string	&Client::get_realname() const
{
	return _realname;
}

const std::string	&Client::get_input_buffer() const
{
	return _input_buffer;
}

const std::string	&Client::get_output_buffer() const
{
	return _output_buffer;
}

bool	Client::is_registered() const
{
	return _is_registered;
}

bool	Client::has_password() const
{
	return _is_password_valid;
}

bool	Client::has_nickname() const
{
	return !_nickname.empty();
}

bool	Client::has_username() const
{
	return !_username.empty();
}

void	Client::set_nickname(const std::string &nickname)
{
	_nickname = nickname;
}

void	Client::set_username(const std::string &username)
{
	_username = username;
}

void	Client::set_realname(const std::string &realname)
{
	_realname = realname;
}

void	Client::set_registered(bool value)
{
	_is_registered = value;
}

void	Client::set_password_valid(bool value)
{
	_is_password_valid = value;
}

void	Client::append_received_data(const std::string &data)
{
	_input_buffer += data;
}

void	Client::clear_received_data()
{
	_input_buffer.clear();
}

void	Client::queue_outgoing_data(const std::string &data)
{
	_output_buffer += data;
}

void	Client::remove_sent_data(std::size_t byte_count)
{
	if (byte_count >= _output_buffer.size())
		_output_buffer.clear();
	else
		_output_buffer.erase(0, byte_count);
}