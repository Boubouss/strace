NAME		:= ft_strace

CC			:= gcc
CFLAGS		:= -Wall -Wextra -Werror -g3
CPPFLAGS	:= -Iinclude -MMD -MP

SRC_DIR		:= src
OBJ_DIR		:= obj

SRCS		:= main.c \
					 parsing.c \
					 tracer.c \
					 decode.c \
					 print.c \
					 ref_table.c \
					 stats.c

OBJS		:= $(SRCS:%.c=$(OBJ_DIR)/%.o)
DEPS		:= $(OBJS:.o=.d)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

-include $(DEPS)

.PHONY: all clean fclean re
