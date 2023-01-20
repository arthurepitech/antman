##
## EPITECH PROJECT, 2023
## antman
## File description:
## Builds giantman; the Makefile at the root builds both programs
##

ROOT	=	..
include $(ROOT)/build.mk

NAME	=	giantman

all: $(NAME)

$(NAME): $(LIB_SRC) src/main.c $(HEADERS)
	$(CC) $(CFLAGS) $(SUBJECT_FLAGS) $(INCLUDES) $(CPPFLAGS) -o $@ \
		$(filter %.c,$^) $(LDFLAGS)

clean:
	rm -f *.o *.gcda *.gcno

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
