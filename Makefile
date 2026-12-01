##
## EPITECH PROJECT, 2023
## antman
## File description:
## Builds antman and giantman, runs the tests, builds the web demo
##

CC			?=	cc
CFLAGS		+=	-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 \
				-Wconversion -Wsign-conversion -O2
CPPFLAGS	+=	-Iinclude

LIB_SRC		=	lib/byte_buffer.c		\
				lib/file_io.c			\
				lib/crc32.c				\
				lib/range_coder.c		\
				lib/match_finder.c		\
				lib/lz_tokens.c			\
				lib/lz_encoder.c		\
				lib/lz_decoder.c		\
				lib/ppm_layout.c		\
				lib/image_model.c		\
				lib/ppm_codec.c			\
				lib/container.c			\
				lib/codec.c				\
				lib/cli.c
HEADERS		=	$(wildcard include/*.h)

ANTMAN		=	antman/antman
GIANTMAN	=	giantman/giantman
UNIT_TESTS	=	unit_tests
# Criterion's headers are not pedantic C11 clean, and tests compare enums.
TEST_FLAGS	=	-Wno-pedantic -Wno-conversion -Wno-sign-conversion

all: $(ANTMAN) $(GIANTMAN)

$(ANTMAN): $(LIB_SRC) antman/src/main.c $(HEADERS)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $(filter %.c,$^) $(LDFLAGS)

$(GIANTMAN): $(LIB_SRC) giantman/src/main.c $(HEADERS)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $(filter %.c,$^) $(LDFLAGS)

$(UNIT_TESTS): $(LIB_SRC) $(wildcard tests/unit/*.c) $(HEADERS) tests/unit/helpers.h
	$(CC) $(CFLAGS) $(CPPFLAGS) $(TEST_FLAGS) --coverage -o $@ \
		$(filter %.c,$^) $(LDFLAGS) -lcriterion

unit: $(UNIT_TESTS)
	./$(UNIT_TESTS)

clean:
	rm -f *.gcda *.gcno

fclean: clean
	rm -f $(ANTMAN) $(GIANTMAN) $(UNIT_TESTS)

re: fclean all

.PHONY: all unit clean fclean re
