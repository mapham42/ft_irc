#ifndef CHANNEL_HPP
#define CHANNEL_HPP

#include <set>
#include <string>

class Client;

class Channel
{
	public:
		Channel();
		Channel(const std::string &name);
		Channel(const Channel &other);
		Channel	&operator=(const Channel &other);
		~Channel();

		const std::string	&get_name() const;
		const std::string	&get_topic() const;
		const std::string	&get_key() const;
		int					get_user_limit() const;
		const std::set<int>	&get_client_fds() const;

		bool	is_invite_only() const;
		bool	is_topic_restricted() const;
		bool	contains_client(int client_fd) const;
		bool	is_channel_operator(int client_fd) const;
		bool	is_client_invited(int client_fd) const;

		void	add_client(int client_fd);
		void	remove_client(int client_fd);
		void	grant_operator_privilege(int client_fd);
		void	revoke_operator_privilege(int client_fd);

		void	set_topic(const std::string &topic);
		void	set_invite_only(bool value);
		void	set_topic_restricted(bool value);
		void	set_key(const std::string &key);
		void	remove_key();
		void	set_user_limit(int user_limit);
		void	remove_user_limit();

		void	invite_client(int client_fd);
		void	remove_client_invitation(int client_fd);

	private:
		std::string		_name;
		std::string		_topic;
		std::string		_key;
		bool			_is_invite_only;
		bool			_is_topic_restricted;
		int				_user_limit;
		std::set<int>	_client_fds;
		std::set<int>	_operator_fds;
		std::set<int>	_invited_client_fds;
};

#endif