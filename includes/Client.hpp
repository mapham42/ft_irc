#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <cstddef>
#include <string>

class Client
{
	public:
		Client();
		Client(int fd, const std::string &host);
		Client(const Client &other);
		Client	&operator=(const Client &other);
		~Client();

		int					get_fd() const;
		const std::string	&get_host() const;
		const std::string	&get_nickname() const;
		const std::string	&get_username() const;
		const std::string	&get_realname() const;
		const std::string	&get_input_buffer() const;
		const std::string	&get_output_buffer() const;
		bool				is_registered() const;
		bool				has_password() const;
		bool				has_nickname() const;
		bool				has_username() const;

		void	set_nickname(const std::string &nickname);
		void	set_username(const std::string &username);
		void	set_realname(const std::string &realname);
		void	set_registered(bool value);
		void	set_password_valid(bool value);

		void	append_received_data(const std::string &data);
		void	clear_received_data();
		void	queue_outgoing_data(const std::string &data);
		void	remove_sent_data(std::size_t byte_count);

	private:
		int			_fd;
		std::string	_host;
		std::string	_nickname;
		std::string	_username;
		std::string	_realname;
		std::string	_input_buffer;
		std::string	_output_buffer;
		bool		_is_registered;
		bool		_is_password_valid;
};

#endif