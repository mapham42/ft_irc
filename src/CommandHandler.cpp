#include "CommandHandler.hpp"

#include "Channel.hpp"
#include "Client.hpp"
#include "Server.hpp"
#include "utils.hpp"

#include <cstdlib>
#include <map>
#include <set>

void	CommandHandler::execute_command(Server &server, Client &client,
	const std::string &command_name,
	const std::vector<std::string> &parameters,
	const std::string &trailing_parameter)
{
	if (command_name == "CAP")
		handle_cap(server, client, parameters);
	else if (command_name == "PASS")
		handle_pass(server, client, parameters);
	else if (command_name == "NICK")
		handle_nick(server, client, parameters, trailing_parameter);
	else if (command_name == "USER")
		handle_user(server, client, parameters, trailing_parameter);
	else if (!client.is_registered())
		server.queue_message(client, ":ircserv 451 * :You have not registered");
	else if (command_name == "PING")
		handle_ping(server, client, parameters, trailing_parameter);
	else if (command_name == "JOIN")
		handle_join(server, client, parameters, trailing_parameter);
	else if (command_name == "PART")
		handle_part(server, client, parameters, trailing_parameter);
	else if (command_name == "PRIVMSG")
		handle_privmsg(server, client, parameters, trailing_parameter);
	else if (command_name == "TOPIC")
		handle_topic(server, client, parameters, trailing_parameter);
	else if (command_name == "INVITE")
		handle_invite(server, client, parameters);
	else if (command_name == "KICK")
		handle_kick(server, client, parameters, trailing_parameter);
	else if (command_name == "MODE")
		handle_mode(server, client, parameters);
	else if (command_name == "QUIT")
		handle_quit(server, client, trailing_parameter);
	else
		server.queue_message(client, ":ircserv 421 " + client.get_nickname() + " " + command_name + " :Unknown command");
}

void	CommandHandler::handle_cap(Server &server, Client &client,
	const std::vector<std::string> &parameters)
{
	if (!parameters.empty() && parameters[0] == "LS")
		server.queue_message(client, ":ircserv CAP * LS :");
	else if (!parameters.empty() && parameters[0] == "END")
		return;
}

void	CommandHandler::handle_pass(Server &server, Client &client,
	const std::vector<std::string> &parameters)
{
	if (client.is_registered())
	{
		server.queue_message(client, ":ircserv 462 " + client.get_nickname() + " :You may not reregister");
		return;
	}
	if (parameters.empty())
	{
		server.queue_message(client, ":ircserv 461 * PASS :Not enough parameters");
		return;
	}
	if (parameters[0] == server._password)
		client.set_password_valid(true);
	else
	{
		client.set_password_valid(false);
		server.queue_message(client, ":ircserv 464 * :Password incorrect");
	}
}

void	CommandHandler::handle_nick(Server &server, Client &client,
	const std::vector<std::string> &parameters,
	const std::string &trailing_parameter)
{
	std::string	nickname;

	nickname = trailing_parameter.empty() && !parameters.empty() ? parameters[0] : trailing_parameter;
	if (nickname.empty())
		server.queue_message(client, ":ircserv 431 * :No nickname given");
	else if (!is_valid_nickname(nickname))
		server.queue_message(client, ":ircserv 432 * " + nickname + " :Erroneous nickname");
	else if (server.is_nickname_in_use(nickname, client.get_fd()))
		server.queue_message(client, ":ircserv 433 * " + nickname + " :Nickname is already in use");
	else if (client.is_registered())
		broadcast_nickname_change(server, client, nickname);
	else
	{
		client.set_nickname(nickname);
		try_complete_registration(server, client);
	}
}

void	CommandHandler::broadcast_nickname_change(Server &server,
	Client &client, const std::string &new_nickname)
{
	std::set<int>								recipients;
	std::map<std::string, Channel *>::iterator	channel_iterator;
	const std::set<int>							*member_fds;
	std::string									nick_message;

	nick_message = build_client_prefix(client)
		+ " NICK :" + new_nickname;
	channel_iterator = server._channels.begin();
	while (channel_iterator != server._channels.end())
	{
		if (channel_iterator->second->contains_client(client.get_fd()))
		{
			member_fds = &channel_iterator->second->get_client_fds();
			recipients.insert(member_fds->begin(), member_fds->end());
		}
		++channel_iterator;
	}
	recipients.insert(client.get_fd());
	client.set_nickname(new_nickname);
	for (std::set<int>::const_iterator recipient = recipients.begin();
		recipient != recipients.end(); ++recipient)
	{
		server.queue_client_message(*recipient, nick_message);
	}
}

void	CommandHandler::handle_user(Server &server, Client &client,
	const std::vector<std::string> &parameters,
	const std::string &trailing_parameter)
{
	if (client.is_registered())
	{
		server.queue_message(client, ":ircserv 462 " + client.get_nickname() + " :You may not reregister");
		return;
	}
	if (parameters.size() < 3 || trailing_parameter.empty())
	{
		server.queue_message(client, ":ircserv 461 * USER :Not enough parameters");
		return;
	}
	client.set_username(parameters[0]);
	client.set_realname(trailing_parameter);
	try_complete_registration(server, client);
}

void	CommandHandler::handle_ping(Server &server, Client &client,
	const std::vector<std::string> &parameters,
	const std::string &trailing_parameter)
{
	std::string	ping_token;

	ping_token = trailing_parameter.empty() && !parameters.empty()
		? parameters[0]
		: trailing_parameter;
	if (ping_token.empty())
	{
		server.queue_message(client, ":ircserv 409 " + client.get_nickname() + " :No origin specified");
		return;
	}
	server.queue_message(client, ":ircserv PONG ircserv :" + ping_token);
}

void	CommandHandler::handle_join(Server &server, Client &client,
	const std::vector<std::string> &parameters,
	const std::string &trailing_parameter)
{
	std::string					channel_list;
	std::string					channel_key;
	std::vector<std::string>	channel_names;

	if (parameters.empty() && trailing_parameter.empty())
	{
		server.queue_message(client, ":ircserv 461 " + client.get_nickname() + " JOIN :Not enough parameters");
		return;
	}
	channel_list = parameters.empty() ? trailing_parameter : parameters[0];
	channel_key = parameters.size() > 1 ? parameters[1] : "";
	channel_names = split(channel_list, ',');
	for (std::size_t i = 0; i < channel_names.size(); ++i)
		join_channel(server, client, channel_names[i], channel_key);
}

void	CommandHandler::join_channel(Server &server, Client &client,
	const std::string &channel_name, const std::string &channel_key)
{
	Channel	*channel;

	if (!is_valid_channel_name(channel_name))
	{
		server.queue_message(client, ":ircserv 403 " + client.get_nickname() + " " + channel_name + " :No such channel");
		return;
	}
	channel = server.get_or_create_channel(channel_name);
	if (channel->contains_client(client.get_fd()))
		return;
	if (!can_join_channel(server, client, *channel, channel_key))
		return;
	channel->add_client(client.get_fd());
	channel->remove_client_invitation(client.get_fd());
	if (channel->get_client_fds().size() == 1)
		channel->grant_operator_privilege(client.get_fd());
	server.broadcast_to_all_members(*channel, build_client_prefix(client) + " JOIN :" + channel_name);
	send_join_replies(server, client, *channel);
}

bool	CommandHandler::can_join_channel(Server &server, Client &client,
	Channel &channel, const std::string &channel_key)
{
	if (channel.is_invite_only() && !channel.is_client_invited(client.get_fd()))
	{
		server.queue_message(client, ":ircserv 473 " + client.get_nickname() + " " + channel.get_name() + " :Cannot join channel (+i)");
		return false;
	}
	if (!channel.get_key().empty() && channel.get_key() != channel_key)
	{
		server.queue_message(client, ":ircserv 475 " + client.get_nickname() + " " + channel.get_name() + " :Cannot join channel (+k)");
		return false;
	}
	if (channel.get_user_limit() > 0 && static_cast<int>(channel.get_client_fds().size()) >= channel.get_user_limit())
	{
		server.queue_message(client, ":ircserv 471 " + client.get_nickname() + " " + channel.get_name() + " :Cannot join channel (+l)");
		return false;
	}
	return true;
}

void	CommandHandler::send_join_replies(Server &server, Client &client,
	Channel &channel)
{
	send_topic_reply(server, client, channel);
	server.queue_message(client, build_names_reply(server, client, channel));
	server.queue_message(client, ":ircserv 366 " + client.get_nickname() + " " + channel.get_name() + " :End of /NAMES list");
}

void	CommandHandler::send_topic_reply(Server &server, Client &client,
	Channel &channel)
{
	if (channel.get_topic().empty())
		server.queue_message(client, ":ircserv 331 " + client.get_nickname() + " " + channel.get_name() + " :No topic is set");
	else
		server.queue_message(client, ":ircserv 332 " + client.get_nickname() + " " + channel.get_name() + " :" + channel.get_topic());
}

std::string	CommandHandler::build_names_reply(Server &server,
	Client &client, Channel &channel)
{
	const std::set<int>	&member_fds = channel.get_client_fds();
	std::string			names_reply;
	Client				*member;

	names_reply = ":ircserv 353 " + client.get_nickname() + " = " + channel.get_name() + " :";
	for (std::set<int>::const_iterator member_iterator = member_fds.begin(); member_iterator != member_fds.end(); ++member_iterator)
	{
		member = server._clients[*member_iterator];
		if (member != NULL)
		{
			if (channel.is_channel_operator(*member_iterator))
				names_reply += "@";
			names_reply += member->get_nickname() + " ";
		}
	}
	return names_reply;
}

void	CommandHandler::handle_part(Server &server, Client &client,
	const std::vector<std::string> &parameters,
	const std::string &trailing_parameter)
{
	std::string	channel_name;
	std::string	part_reason;
	Channel		*channel;

	if (parameters.empty())
	{
		server.queue_message(client, ":ircserv 461 " + client.get_nickname() + " PART :Not enough parameters");
		return;
	}
	channel_name = parameters[0];
	channel = server.find_channel(channel_name);
	if (channel == NULL || !channel->contains_client(client.get_fd()))
	{
		server.queue_message(client, ":ircserv 442 " + client.get_nickname() + " " + channel_name + " :You're not on that channel");
		return;
	}
	part_reason = trailing_parameter.empty() ? client.get_nickname() : trailing_parameter;
	server.broadcast_to_all_members(*channel, build_client_prefix(client) + " PART " + channel_name + " :" + part_reason);
	channel->remove_client(client.get_fd());
	if (channel->get_client_fds().empty())
	{
		delete channel;
		server._channels.erase(channel_name);
	}
}

void	CommandHandler::handle_privmsg(Server &server, Client &client,
	const std::vector<std::string> &parameters,
	const std::string &trailing_parameter)
{
	std::string	message_target;

	if (parameters.empty())
	{
		server.queue_message(client, ":ircserv 411 " + client.get_nickname() + " :No recipient given (PRIVMSG)");
		return;
	}
	if (trailing_parameter.empty())
	{
		server.queue_message(client, ":ircserv 412 " + client.get_nickname() + " :No text to send");
		return;
	}
	message_target = parameters[0];
	if (message_target[0] == '#' || message_target[0] == '&')
		send_channel_message(server, client, message_target, trailing_parameter);
	else
		send_private_message(server, client, message_target, trailing_parameter);
}

void	CommandHandler::send_channel_message(Server &server, Client &client,
	const std::string &message_target, const std::string &message)
{
	Channel	*channel;

	channel = server.find_channel(message_target);
	if (channel == NULL || !channel->contains_client(client.get_fd()))
	{
		server.queue_message(client, ":ircserv 404 " + client.get_nickname() + " " + message_target + " :Cannot send to channel");
		return;
	}
	server.broadcast_channel_message(*channel, build_client_prefix(client) + " PRIVMSG " + message_target + " :" + message, client.get_fd());
}

void	CommandHandler::send_private_message(Server &server, Client &client,
	const std::string &message_target, const std::string &message)
{
	Client	*recipient;

	recipient = server.find_client_by_nickname(message_target);
	if (recipient == NULL)
	{
		server.queue_message(client, ":ircserv 401 " + client.get_nickname() + " " + message_target + " :No such nick/channel");
		return;
	}
	server.queue_message(*recipient, build_client_prefix(client) + " PRIVMSG " + message_target + " :" + message);
}

void	CommandHandler::handle_topic(Server &server, Client &client, const std::vector<std::string> &parameters,
	const std::string &trailing_parameter)
{
	Channel	*channel;

	if (parameters.empty())
	{
		server.queue_message(client, ":ircserv 461 " + client.get_nickname() + " TOPIC :Not enough parameters");
		return;
	}
	channel = server.find_channel(parameters[0]);
	if (channel == NULL)
	{
		server.queue_message(client, ":ircserv 403 " + client.get_nickname() + " " + parameters[0] + " :No such channel");
		return;
	}
	if (!channel->contains_client(client.get_fd()))
	{
		server.queue_message(client, ":ircserv 442 " + client.get_nickname() + " " + parameters[0] + " :You're not on that channel");
		return;
	}
	if (trailing_parameter.empty())
	{
		send_topic_reply(server, client, *channel);
		return;
	}
	if (channel->is_topic_restricted() && !channel->is_channel_operator(client.get_fd()))
	{
		server.queue_message(client, ":ircserv 482 " + client.get_nickname() + " " + parameters[0] + " :You're not channel operator");
		return;
	}
	channel->set_topic(trailing_parameter);
	server.broadcast_to_all_members(*channel, build_client_prefix(client) + " TOPIC " + parameters[0] + " :" + trailing_parameter);
}

void	CommandHandler::handle_invite(Server &server, Client &client,
	const std::vector<std::string> &parameters)
{
	Channel	*channel;
	Client	*target_client;

	if (parameters.size() < 2)
	{
		server.queue_message(client, ":ircserv 461 " + client.get_nickname() + " INVITE :Not enough parameters");
		return;
	}
	channel = server.find_channel(parameters[1]);
	if (channel == NULL)
	{
		server.queue_message(client, ":ircserv 403 " + client.get_nickname() + " " + parameters[1] + " :No such channel");
		return;
	}
	if (!channel->contains_client(client.get_fd()))
	{
		server.queue_message(client, ":ircserv 442 " + client.get_nickname() + " " + parameters[1] + " :You're not on that channel");
		return;
	}
	if (!channel->is_channel_operator(client.get_fd()))
	{
		server.queue_message(client, ":ircserv 482 " + client.get_nickname() + " " + parameters[1] + " :You're not channel operator");
		return;
	}
	target_client = server.find_client_by_nickname(parameters[0]);
	if (target_client == NULL)
	{
		server.queue_message(client, ":ircserv 401 " + client.get_nickname() + " " + parameters[0] + " :No such nick/channel");
		return;
	}
	if (channel->contains_client(target_client->get_fd()))
	{
		server.queue_message(client, ":ircserv 443 " + client.get_nickname() + " " + parameters[0] + " " + parameters[1] + " :is already on channel");
		return;
	}
	channel->invite_client(target_client->get_fd());
	server.queue_message(client, ":ircserv 341 " + client.get_nickname() + " " + parameters[0] + " " + parameters[1]);
	server.queue_message(*target_client, build_client_prefix(client) + " INVITE " + parameters[0] + " :" + parameters[1]);
}

void	CommandHandler::handle_kick(Server &server, Client &client,
	const std::vector<std::string> &parameters,
	const std::string &trailing_parameter)
{
	Channel		*channel;
	Client		*target_client;
	std::string	kick_reason;

	if (parameters.size() < 2)
	{
		server.queue_message(client, ":ircserv 461 " + client.get_nickname() + " KICK :Not enough parameters");
		return;
	}
	kick_reason = trailing_parameter.empty() ? client.get_nickname() : trailing_parameter;
	channel = server.find_channel(parameters[0]);
	if (channel == NULL)
	{
		server.queue_message(client, ":ircserv 403 " + client.get_nickname() + " " + parameters[0] + " :No such channel");
		return;
	}
	if (!channel->contains_client(client.get_fd()))
	{
		server.queue_message(client, ":ircserv 442 " + client.get_nickname() + " " + parameters[0] + " :You're not on that channel");
		return;
	}
	if (!channel->is_channel_operator(client.get_fd()))
	{
		server.queue_message(client, ":ircserv 482 " + client.get_nickname() + " " + parameters[0] + " :You're not channel operator");
		return;
	}
	target_client = server.find_client_by_nickname(parameters[1]);
	if (target_client == NULL || !channel->contains_client(target_client->get_fd()))
	{
		server.queue_message(client, ":ircserv 442 " + client.get_nickname() + " " + parameters[0] + " :They aren't on that channel");
		return;
	}
	server.broadcast_to_all_members(*channel, build_client_prefix(client) + " KICK " + parameters[0] + " " + parameters[1] + " :" + kick_reason);
	channel->remove_client(target_client->get_fd());
	if (channel->get_client_fds().empty())
	{
		delete channel;
		server._channels.erase(parameters[0]);
	}
}

void	CommandHandler::handle_mode(Server &server, Client &client,
	const std::vector<std::string> &parameters)
{
	Channel	*channel;
	Client	*target_client;
	char	mode_character;
	bool	is_adding_mode;

	if (parameters.empty())
	{
		server.queue_message(client, ":ircserv 461 " + client.get_nickname() + " MODE :Not enough parameters");
		return;
	}
	if (parameters[0][0] != '#' && parameters[0][0] != '&')
		return;
	channel = server.find_channel(parameters[0]);
	if (channel == NULL)
	{
		server.queue_message(client, ":ircserv 403 " + client.get_nickname() + " " + parameters[0] + " :No such channel");
		return;
	}
	if (!channel->contains_client(client.get_fd()))
	{
		server.queue_message(client, ":ircserv 442 " + client.get_nickname() + " " + parameters[0] + " :You're not on that channel");
		return;
	}
	if (parameters.size() == 1)
	{
		send_channel_modes(server, client, *channel);
		return;
	}
	if (!channel->is_channel_operator(client.get_fd()))
	{
		server.queue_message(client, ":ircserv 482 " + client.get_nickname() + " " + parameters[0] + " :You're not channel operator");
		return;
	}
	if (parameters[1].size() != 2 || (parameters[1][0] != '+' && parameters[1][0] != '-'))
	{
		server.queue_message(client, ":ircserv 472 " + client.get_nickname() + " " + parameters[1] + " :Invalid MODE syntax, use one mode at a time");
		return;
	}
	if (parameters[1][1] != 'i' && parameters[1][1] != 't' && parameters[1][1] != 'k' && parameters[1][1] != 'o' && parameters[1][1] != 'l')
	{
		server.queue_message(client, ":ircserv 472 " + client.get_nickname() + " " + parameters[1][1] + " :is unknown mode char to me");
		return;
	}
	mode_character = parameters[1][1];
	is_adding_mode = parameters[1][0] == '+';
	if (((mode_character == 'k' || mode_character == 'l') && is_adding_mode && parameters.size() < 3) || (mode_character == 'o' && parameters.size() < 3))
	{
		server.queue_message(client, ":ircserv 461 " + client.get_nickname() + " MODE :Not enough parameters");
		return;
	}
	if (mode_character == 'l' && is_adding_mode)
	{
		if (!is_positive_number(parameters[2]))
		{
			server.queue_message(client, ":ircserv 696 " + client.get_nickname() + " " + parameters[0] + " l " + parameters[2] + " :Invalid mode parameter");
			return;
		}
	}
	if (mode_character == 'o')
	{
		target_client = server.find_client_by_nickname(parameters[2]);
		if (target_client == NULL)
		{
			server.queue_message(client, ":ircserv 401 " + client.get_nickname() + " " + parameters[2] + " :No such nick/channel");
			return;
		}
		if (!channel->contains_client(target_client->get_fd()))
		{
			server.queue_message(client, ":ircserv 441 " + client.get_nickname() + " " + parameters[2] + " " + parameters[0] + " :They aren't on that channel");
			return;
		}
	}
	if (apply_channel_modes(server, *channel, parameters))
		broadcast_mode_change(server, client, *channel, parameters);
}

void	CommandHandler::send_channel_modes(Server &server, Client &client,
	Channel &channel)
{
	std::string	modes;

	modes = "+";
	if (channel.is_invite_only())
		modes += "i";
	if (channel.is_topic_restricted())
		modes += "t";
	if (!channel.get_key().empty())
		modes += "k";
	if (channel.get_user_limit() > 0)
		modes += "l";
	server.queue_message(client, ":ircserv 324 " + client.get_nickname() + " " + channel.get_name() + " " + modes);
	if (!channel.get_key().empty())
		server.queue_message(client, ":ircserv 329 " + client.get_nickname() + " " + channel.get_name() + " " + channel.get_key());
}

bool	CommandHandler::apply_channel_modes(Server &server, Channel &channel, const std::vector<std::string> &parameters)
{
	ModeState	mode_state;
	char		mode_sign;
	char		mode_character;

	if (parameters[1].size() != 2)
		return false;
	mode_sign = parameters[1][0];
	mode_character = parameters[1][1];
	if (mode_sign != '+' && mode_sign != '-')
		return false;
	mode_state.is_adding_mode = mode_sign == '+';
	mode_state.parameters = &parameters;
	mode_state.parameter_index = 2;
	return apply_channel_mode(server, channel, mode_character, mode_state);
}

bool	CommandHandler::apply_channel_mode(Server &server, Channel &channel, char mode_character, ModeState &mode_state)
{
	if (mode_character == 'i')
	{
		if (channel.is_invite_only() == mode_state.is_adding_mode)
			return false;
		channel.set_invite_only(mode_state.is_adding_mode);
		return true;
	}
	if (mode_character == 't')
	{
		if (channel.is_topic_restricted() == mode_state.is_adding_mode)
			return false;
		channel.set_topic_restricted(mode_state.is_adding_mode);
		return true;
	}
	if (mode_character == 'k')
		return apply_channel_key_mode(channel, mode_state);
	if (mode_character == 'l')
		return apply_user_limit_mode(channel, mode_state);
	if (mode_character == 'o')
		return apply_operator_mode(server, channel, mode_state);
	return false;
}

bool	CommandHandler::apply_channel_key_mode(Channel &channel, ModeState &mode_state)
{
	std::string	key_parameter;

	if (!mode_state.is_adding_mode)
	{
		if (channel.get_key().empty())
			return false;
		channel.remove_key();
		return true;
	}
	if (mode_state.parameter_index >= mode_state.parameters->size())
		return false;
	key_parameter =
		(*mode_state.parameters)[mode_state.parameter_index];
	if (key_parameter.empty()
		|| channel.get_key() == key_parameter)
		return false;
	channel.set_key(key_parameter);
	return true;
}

bool	CommandHandler::apply_user_limit_mode(Channel &channel,
	ModeState &mode_state)
{
	std::string	limit_parameter;
	int			user_limit;

	if (!mode_state.is_adding_mode)
	{
		if (channel.get_user_limit() == 0)
			return false;
		channel.remove_user_limit();
		return true;
	}
	if (mode_state.parameter_index >= mode_state.parameters->size())
		return false;
	limit_parameter = (*mode_state.parameters)[mode_state.parameter_index];
	if (!is_positive_number(limit_parameter))
		return false;
	user_limit = std::atoi(limit_parameter.c_str());
	if (user_limit <= 0
		|| channel.get_user_limit() == user_limit)
		return false;
	channel.set_user_limit(user_limit);
	return true;
}

bool	CommandHandler::apply_operator_mode(Server &server, Channel &channel,
	ModeState &mode_state)
{
	Client	*target_client;

	if (mode_state.parameter_index >= mode_state.parameters->size())
		return false;
	target_client = server.find_client_by_nickname(
			(*mode_state.parameters)[mode_state.parameter_index]);
	if (target_client == NULL
		|| !channel.contains_client(target_client->get_fd()))
		return false;
	if (mode_state.is_adding_mode)
	{
		if (channel.is_channel_operator(target_client->get_fd()))
			return false;
		channel.grant_operator_privilege(target_client->get_fd());
	}
	else
	{
		if (!channel.is_channel_operator(target_client->get_fd()))
			return false;
		channel.revoke_operator_privilege(target_client->get_fd());
	}
	return true;
}

void	CommandHandler::broadcast_mode_change(Server &server, Client &client,
	Channel &channel, const std::vector<std::string> &parameters)
{
	std::string	mode_message;

	mode_message = build_client_prefix(client) + " MODE " + parameters[0] + " " + parameters[1];
	for (std::size_t i = 2; i < parameters.size(); ++i)
		mode_message += " " + parameters[i];
	server.broadcast_to_all_members(channel, mode_message);
}

void	CommandHandler::handle_quit(Server &server, Client &client,
	const std::string &trailing_parameter)
{
	std::string	quit_reason;
	std::string	quit_message;
	Channel		*channel;

	quit_reason = trailing_parameter.empty() ? "Client Quit" : trailing_parameter;
	quit_message = build_client_prefix(client) + " QUIT :" + quit_reason;
	for (std::map<std::string, Channel *>::iterator channel_iterator = server._channels.begin(); channel_iterator != server._channels.end(); ++channel_iterator)
	{
		channel = channel_iterator->second;
		if (channel->contains_client(client.get_fd()))
		{
			server.broadcast_channel_message(*channel, quit_message, client.get_fd());
			channel->remove_client(client.get_fd());
		}
	}
	server.disconnect_client(client.get_fd());
}

std::string	CommandHandler::build_client_prefix(const Client &client)
{
	return ":" + client.get_nickname() + "!" + client.get_username() + "@" + client.get_host();
}

void	CommandHandler::try_complete_registration(Server &server,
	Client &client)
{
	if (!client.is_registered() && client.has_password() && client.has_nickname() && client.has_username())
		server.complete_registration(client);
}