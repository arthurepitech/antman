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
	$(MAKE) clean -C ./antman
	$(MAKE) clean -C ./giantman

fclean:
	$(MAKE) fclean -C ./antman
	$(MAKE) fclean -C ./giantman

re:
	$(MAKE) re -C ./antman
	$(MAKE) re -C ./giantman

.PHONY: all clean fclean re
