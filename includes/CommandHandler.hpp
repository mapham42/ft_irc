#ifndef COMMAND_HANDLER_HPP
#define COMMAND_HANDLER_HPP

#include <cstddef>
#include <string>
#include <vector>

class Channel;
class Client;
class Server;

class CommandHandler
{
	public:
		static void	execute_command(Server &server, Client &client,
			const std::string &command_name,
			const std::vector<std::string> &parameters,
			const std::string &trailing_parameter);

	private:
		struct ModeState
		{
			bool							is_adding_mode;
			const std::vector<std::string>	*parameters;
			std::size_t						parameter_index;
		};

		static void	handle_cap(Server &server, Client &client,
			const std::vector<std::string> &parameters);
		static void	handle_pass(Server &server, Client &client,
			const std::vector<std::string> &parameters);
		static void	handle_nick(Server &server, Client &client,
			const std::vector<std::string> &parameters,
			const std::string &trailing_parameter);
		static void	handle_user(Server &server, Client &client,
			const std::vector<std::string> &parameters,
			const std::string &trailing_parameter);
		static void	handle_ping(Server &server, Client &client,
			const std::vector<std::string> &parameters,
			const std::string &trailing_parameter);
		static void	handle_join(Server &server, Client &client,
			const std::vector<std::string> &parameters,
			const std::string &trailing_parameter);
		static void	handle_part(Server &server, Client &client,
			const std::vector<std::string> &parameters,
			const std::string &trailing_parameter);
		static void	handle_privmsg(Server &server, Client &client,
			const std::vector<std::string> &parameters,
			const std::string &trailing_parameter);
		static void	handle_topic(Server &server, Client &client,
			const std::vector<std::string> &parameters,
			const std::string &trailing_parameter);
		static void	handle_invite(Server &server, Client &client,
			const std::vector<std::string> &parameters);
		static void	handle_kick(Server &server, Client &client,
			const std::vector<std::string> &parameters,
			const std::string &trailing_parameter);
		static void	handle_mode(Server &server, Client &client,
			const std::vector<std::string> &parameters);
		static void	handle_quit(Server &server, Client &client,
			const std::string &trailing_parameter);

		static void	join_channel(Server &server, Client &client,
			const std::string &channel_name,
			const std::string &channel_key);
		static bool	can_join_channel(Server &server, Client &client,
			Channel &channel, const std::string &channel_key);
		static void	send_join_replies(Server &server, Client &client,
			Channel &channel);
		static void	send_topic_reply(Server &server, Client &client,
			Channel &channel);
		static std::string	build_names_reply(Server &server,
			Client &client, Channel &channel);

		static void	send_channel_message(Server &server, Client &client,
			const std::string &message_target,
			const std::string &message);
		static void	send_private_message(Server &server, Client &client,
			const std::string &message_target,
			const std::string &message);

		static void	send_channel_modes(Server &server, Client &client,
			Channel &channel);
		static bool	apply_channel_modes(Server &server, Channel &channel,
			const std::vector<std::string> &parameters);
		static bool	apply_channel_mode(Server &server, Channel &channel, char mode_character, 
			ModeState &mode_state);
		static bool	apply_channel_key_mode(Channel &channel, ModeState &mode_state);
		static bool	apply_user_limit_mode(Channel &channel, ModeState &mode_state);
		static bool	apply_operator_mode(Server &server, Channel &channel,
			ModeState &mode_state);
		static void	broadcast_nickname_change(Server &server, Client &client,
			const std::string &new_nickname);
		static void	broadcast_mode_change(Server &server, Client &client, Channel &channel,
			const std::vector<std::string> &parameters);
		static std::string	build_client_prefix(const Client &client);
		static void			try_complete_registration(Server &server,
			Client &client);
};

#endif