##
## EPITECH PROJECT, 2022
## C Pool
## File description:
## Makefile
##

NAME	=	giantman

SRC		+=	src/main.c				\
			src/giantman.c			\
			src/load_file_in_mem.c 	\
			src/check_compression.c \

OBJ		+=	$(SRC:.c=.o)

all: 	$(NAME)

$(NAME): $(OBJ)
	$(MAKE) -C ../lib/my/
	cc -o $(NAME) $(OBJ) -I./include -lmy -L../lib

%.o: %.c
	@@cc -g3 -W -Wall -Wextra -o $@ -c $<

unit_tests: fclean all
	cc tests/*.c -o unit_tests -I./include -L./ -lmy --coverage -lcriterion

run_tests: unit_tests
	./unit_tests

clean:
	@@$(shell find . -name "*.o" -delete)
	@@$(shell find . -name "*~" -delete)
	@@$(shell find . -name "\#*\#" -delete)
	@@$(shell find . -name "vgcore.*" -delete)
	@@$(shell find . -name "*.log*" -delete)

fclean: clean
	@@rm -f $(NAME)
	$(MAKE) fclean -C ../lib/my/

re: fclean all clean
	$(MAKE) re -C ../lib/my/

.PHONY: all clean fclean re
