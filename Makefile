##
## EPITECH PROJECT, 2022
## Antman
## File description:
## Makefile
##

all:
	$(MAKE)  -C ./antman
	$(MAKE)  -C ./giantman

clean:
	rm -f *.data
	rm -f *.log
	$(MAKE) clean -C ./antman
	$(MAKE) clean -C ./giantman

fclean: clean
	$(MAKE) fclean -C ./antman
	$(MAKE) fclean -C ./giantman

re: clean fclean all
	$(MAKE) re -C ./antman
	$(MAKE) re -C ./giantman

.PHONY: all clean fclean re
