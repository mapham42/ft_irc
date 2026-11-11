#ifndef SERVER_HPP
#define SERVER_HPP

#include <csignal>
#include <map>
#include <poll.h>
#include <string>
#include <vector>

class Channel;
class Client;
class CommandHandler;

class Server
{
	friend class CommandHandler;

	public:
		Server(int port, const std::string &password);
		~Server();

		void	run();

	private:
		int									_listen_fd;
		int									_port;
		std::string							_password;
		std::vector<struct pollfd>			_poll_fds;
		std::map<int, Client *>				_clients;
		std::map<std::string, Channel *>	_channels;
		bool								_is_running;

		void	initialize_listening_socket();
		void	create_listening_socket();
		void	configure_listening_socket();
		void	bind_listening_socket();
		void	start_listening();
		void	close_listening_socket();

		void			add_poll_fd(int poll_fd, short events);
		void			remove_poll_fd(int poll_fd);
		void			update_poll_events(int poll_fd, short events);
		struct pollfd	*find_poll_fd(int poll_fd);

		void	collect_ready_events(std::vector<int> &ready_fds,
					std::vector<short> &ready_events) const;
		void	process_ready_events(const std::vector<int> &ready_fds,
					const std::vector<short> &ready_events);
		void	process_ready_event(int ready_fd, short returned_events);

		void	accept_new_client();
		void	receive_client_data(int client_fd);
		void	send_queued_data(int client_fd);
		void	disconnect_client(int client_fd);
		void	remove_client_from_channels(Client &client);
		void	destroy_client_connection(int client_fd);
		void	remove_empty_channels();

		void		process_received_commands(Client &client);
		void		parse_and_execute_command(Client &client, const std::string &command_line);
		std::string	extract_trailing_parameter(std::string &command_content);
		void		collect_command_parameters(const std::vector<std::string> &tokens, std::vector<std::string> &parameters);
		void		convert_to_uppercase(std::string &text);
		void		complete_registration(Client &client);

		bool		is_nickname_in_use(const std::string &nickname, int excluded_fd) const;
		Client		*find_client_by_nickname(const std::string &nickname) const;
		Channel		*find_channel(const std::string &channel_name) const;
		Channel		*get_or_create_channel(const std::string &channel_name);

		void		queue_client_message(int client_fd, const std::string &message);
		void		queue_message(Client &client, const std::string &message);		
		void		broadcast_channel_message(Channel &channel, const std::string &message, int excluded_fd);
		void		broadcast_to_all_members(Channel &channel, const std::string &message);
		static void	handle_shutdown_signal(int signal_number);
		
		static volatile sig_atomic_t	_signal_received;
};

#endif