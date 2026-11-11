NAME			= ircserv

CC				= c++
FLAGS			= -Wall -Wextra -Werror -std=c++98
CPPFLAGS		= -Iincludes

SRC_DIR			= src
OBJ_DIR			= obj
INCLUDE_DIR		= includes

SRC				= main.cpp \
				  Server.cpp \
				  Client.cpp \
				  Channel.cpp \
				  CommandHandler.cpp \
				  utils.cpp

OBJECTS			= $(addprefix $(OBJ_DIR)/, $(SRC:.cpp=.o))

HEADERS			= $(INCLUDE_DIR)/Server.hpp \
				  $(INCLUDE_DIR)/Client.hpp \
				  $(INCLUDE_DIR)/Channel.hpp \
				  $(INCLUDE_DIR)/CommandHandler.hpp \
				  $(INCLUDE_DIR)/utils.hpp

all: $(NAME)

$(NAME): $(OBJECTS)
	$(CC) $(FLAGS) $(OBJECTS) -o $(NAME)

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp $(HEADERS) | $(OBJ_DIR)
	$(CC) $(FLAGS) $(CPPFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re