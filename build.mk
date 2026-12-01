##
## EPITECH PROJECT, 2023
## antman
## File description:
## Shared by the three Makefiles: compiler flags and the library sources.
## ROOT is the path from the including Makefile to the repository root.
##

CC			?=	cc
CFLAGS		+=	-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 \
				-Wconversion -Wsign-conversion -O2
INCLUDES	=	-I$(ROOT)/include

# The subject authorizes open, read, write, close, malloc, free and stat
# only: no builtin, no fortified variant, and (for GCC) no loop turned into a
# call to memcpy or memset. Kept apart from CFLAGS, which callers override.
GCC_ONLY	:=	$(if $(findstring Free Software,$(shell $(CC) --version \
				2>/dev/null)),-fno-tree-loop-distribute-patterns)
SUBJECT_FLAGS	=	-fno-builtin -U_FORTIFY_SOURCE $(GCC_ONLY)

LIB_SRC		=	$(ROOT)/lib/byte_buffer.c	\
				$(ROOT)/lib/bytes.c			\
				$(ROOT)/lib/output.c		\
				$(ROOT)/lib/file_io.c		\
				$(ROOT)/lib/crc32.c			\
				$(ROOT)/lib/range_coder.c	\
				$(ROOT)/lib/match_finder.c	\
				$(ROOT)/lib/lz_tokens.c		\
				$(ROOT)/lib/lz_encoder.c	\
				$(ROOT)/lib/lz_decoder.c	\
				$(ROOT)/lib/ppm_layout.c	\
				$(ROOT)/lib/image_model.c	\
				$(ROOT)/lib/ppm_codec.c		\
				$(ROOT)/lib/container.c		\
				$(ROOT)/lib/codec.c			\
				$(ROOT)/lib/cli.c
HEADERS		=	$(wildcard $(ROOT)/include/*.h)
