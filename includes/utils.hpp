#ifndef UTILS_HPP
#define UTILS_HPP

#include <string>
#include <vector>

std::string					integer_to_string(int value);
std::vector<std::string>	split(const std::string &str, char delimiter);
std::string					trim(const std::string &str);
bool						is_valid_nickname(const std::string &nickname);
bool						is_valid_channel_name(const std::string &channel_name);
bool						set_non_blocking(int file_descriptor);
bool                        is_positive_number(const std::string &value);

#endif