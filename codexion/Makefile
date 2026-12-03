NAME		= codexion

CC			= cc
CFLAGS		= -Wall -Wextra -Werror -pthread

SRC_DIR		= src
SRCS		= $(SRC_DIR)/main.c \
			  $(SRC_DIR)/parse.c \
			  $(SRC_DIR)/init.c \
			  $(SRC_DIR)/heap.c \
			  $(SRC_DIR)/arbiter.c \
			  $(SRC_DIR)/dongle.c \
			  $(SRC_DIR)/coder.c \
			  $(SRC_DIR)/monitor.c \
			  $(SRC_DIR)/utils.c
OBJS		= $(SRCS:.c=.o)
HEADER		= $(SRC_DIR)/codexion.h

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

$(SRC_DIR)/%.o: $(SRC_DIR)/%.c $(HEADER)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
