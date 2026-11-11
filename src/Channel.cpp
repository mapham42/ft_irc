#include "Channel.hpp"

Channel::Channel()
	: _is_invite_only(false),
	  _is_topic_restricted(true),
	  _user_limit(0)
{
}

Channel::Channel(const std::string &channel_name)
	: _name(channel_name),
	  _is_invite_only(false),
	  _is_topic_restricted(true),
	  _user_limit(0)
{
}

Channel::Channel(const Channel &other)
{
	*this = other;
}

Channel	&Channel::operator=(const Channel &other)
{
	if (this == &other)
		return *this;
	_name = other._name;
	_topic = other._topic;
	_key = other._key;
	_is_invite_only = other._is_invite_only;
	_is_topic_restricted = other._is_topic_restricted;
	_user_limit = other._user_limit;
	_client_fds = other._client_fds;
	_operator_fds = other._operator_fds;
	_invited_client_fds = other._invited_client_fds;
	return *this;
}

Channel::~Channel()
{
}

const std::string	&Channel::get_name() const
{
	return _name;
}

const std::string	&Channel::get_topic() const
{
	return _topic;
}

const std::string	&Channel::get_key() const
{
	return _key;
}

int	Channel::get_user_limit() const
{
	return _user_limit;
}

const std::set<int>	&Channel::get_client_fds() const
{
	return _client_fds;
}

bool	Channel::is_invite_only() const
{
	return _is_invite_only;
}

bool	Channel::is_topic_restricted() const
{
	return _is_topic_restricted;
}

bool	Channel::contains_client(int client_fd) const
{
	return _client_fds.find(client_fd) != _client_fds.end();
}

bool	Channel::is_channel_operator(int client_fd) const
{
	return _operator_fds.find(client_fd) != _operator_fds.end();
}

bool	Channel::is_client_invited(int client_fd) const
{
	return _invited_client_fds.find(client_fd) != _invited_client_fds.end();
}

void	Channel::add_client(int client_fd)
{
	_client_fds.insert(client_fd);
}

void	Channel::remove_client(int client_fd)
{
	_client_fds.erase(client_fd);
	_operator_fds.erase(client_fd);
	_invited_client_fds.erase(client_fd);
}

void	Channel::grant_operator_privilege(int client_fd)
{
	_operator_fds.insert(client_fd);
}

void	Channel::revoke_operator_privilege(int client_fd)
{
	_operator_fds.erase(client_fd);
}

void	Channel::set_topic(const std::string &topic)
{
	_topic = topic;
}

void	Channel::set_invite_only(bool value)
{
	_is_invite_only = value;
}

void	Channel::set_topic_restricted(bool value)
{
	_is_topic_restricted = value;
}

void	Channel::set_key(const std::string &key)
{
	_key = key;
}

void	Channel::remove_key()
{
	_key.clear();
}

void	Channel::set_user_limit(int user_limit)
{
	_user_limit = user_limit;
}

void	Channel::remove_user_limit()
{
	_user_limit = 0;
}

void	Channel::invite_client(int client_fd)
{
	_invited_client_fds.insert(client_fd);
}

void	Channel::remove_client_invitation(int client_fd)
{
	_invited_client_fds.erase(client_fd);
}