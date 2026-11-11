#include "utils.hpp"

#include <cctype>
#include <cstdlib>
#include <sstream>

#include <fcntl.h>

std::string	integer_to_string(int value)
{
	std::ostringstream	output_stream;

	output_stream << value;
	return output_stream.str();
}

std::vector<std::string>	split(const std::string &str, char delimiter)
{
	std::vector<std::string>	substrings;
	std::string					current_substring;

	for (std::size_t i = 0; i < str.size(); ++i)
	{
		if (str[i] == delimiter)
		{
			if (!current_substring.empty())
				substrings.push_back(current_substring);
			current_substring.clear();
		}
		else
			current_substring += str[i];
	}
	if (!current_substring.empty())
		substrings.push_back(current_substring);
	return substrings;
}

std::string	trim(const std::string &str)
{
	std::size_t	start;
	std::size_t	end;

	start = 0;
	while (start < str.size()
		&& std::isspace(static_cast<unsigned char>(str[start])))
		++start;
	end = str.size();
	while (end > start
		&& std::isspace(static_cast<unsigned char>(str[end - 1])))
		--end;
	return str.substr(start, end - start);
}

bool	is_valid_nickname(const std::string &nickname)
{
	unsigned char	character;

	if (nickname.empty() || nickname.size() > 9)
		return false;
	for (std::size_t i = 0; i < nickname.size(); ++i)
	{
		character = static_cast<unsigned char>(nickname[i]);
		if (!std::isalnum(character)
			&& nickname[i] != '_'
			&& nickname[i] != '-')
			return false;
	}
	return true;
}

bool	is_valid_channel_name(const std::string &channel_name)
{
	if (channel_name.size() < 2)
		return false;
	if (channel_name[0] != '#' && channel_name[0] != '&')
		return false;
	for (std::size_t i = 1; i < channel_name.size(); ++i)
	{
		if (channel_name[i] == ' '
			|| channel_name[i] == ','
			|| channel_name[i] == '\7')
			return false;
	}
	return true;
}

bool	is_positive_number(const std::string &value)
{
	if (value.empty())
		return false;
	for (std::size_t i = 0; i < value.size(); ++i)
	{
		if (value[i] < '0' || value[i] > '9')
			return false;
	}
	return std::atoi(value.c_str()) > 0;
}

bool	set_non_blocking(int file_descriptor)
{
	return fcntl(file_descriptor, F_SETFL, O_NONBLOCK) != -1;
}