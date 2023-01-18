##
## EPITECH PROJECT, 2022
## C Pool
## File description:
## Makefile
##

NAME	=	antman

SRC		+=	src/main.c					\
			src/display_help.c			\
			src/antman.c				\
			src/init_structure.c 		\
			src/load_file_in_mem.c 		\
			src/check_type_of_file.c	\
			src/compress/compress_html.c		\
			src/compress/compress_lyr.c			\
			src/compress/compress_ppm.c			\
			src/compress/compress_txt.c			\

OBJ		+=	$(SRC:.c=.o)

all: 	$(NAME)

$(NAME): $(OBJ)
	$(MAKE) -C ../lib/my/
	$(MAKE) -C ../lib/error_gestion/
	cc -o $(NAME) $(OBJ) -I./include -lmy -lerror -L../lib

%.o: %.c
	@@cc -g3 -W -Wall -Wextra -o $@ -c $<

unit_tests: fclean all
	cc tests/*.c -o unit_tests -I./include -L./ -lmy --coverage -lcriterion

run_tests: unit_tests
	./unit_tests

clean:
	$(MAKE) clean -C ../lib/my/
	$(MAKE) clean -C ../lib/error_gestion/
	@@$(shell find . -name "*.o" -delete)
	@@$(shell find . -name "*~" -delete)
	@@$(shell find . -name "\#*\#" -delete)
	@@$(shell find . -name "vgcore.*" -delete)
	@@$(shell find . -name "*.log*" -delete)

fclean: clean
	$(MAKE) fclean -C ../lib/my/
	$(MAKE) fclean -C ../lib/error_gestion/
	@@rm -f $(NAME)

re: fclean all clean
	$(MAKE) re -C ../lib/my/
	$(MAKE) re -C ../lib/error_gestion/


.PHONY: all clean fclean re
