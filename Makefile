NAME        = codexion

CC          = cc
CFLAGS      = -Wall -Wextra -Werror -pthread -O2 -fsanitize=thread -g
#CFLAGS      = -pthread -g -O0

SRCS        = main.c \
              parsing.c \
              init.c \
              heap.c \
              heap_bis.c \
              dongle.c \
              dongle_bis.c \
              coder.c \
              monitor.c \
              utils.c \
              utils_bis.c \
              log.c

OBJS        = $(SRCS:.c=.o)
HEADER      = codexion.h

%.o: %.c $(HEADER)
	$(CC) $(CFLAGS) -c $< -o $@

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

all: $(NAME)

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re

