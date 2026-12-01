/*
** EPITECH PROJECT, 2023
** antman
** File description:
** giantman: gives back the original bytes of a file compressed by antman
*/

#include "cli.h"

static const cli_program_t GIANTMAN = {
    "giantman",
    "USAGE\n"
    "    ./giantman compressed_file type > file\n"
    "\n"
    "DESCRIPTION\n"
    "    Decompresses a file made by antman and writes the original bytes on\n"
    "    the standard output, after checking their size and their CRC-32.\n"
    "\n"
    "    type  the type given to antman: 1 text, 2 HTML, 3 PPM image\n"
    "\n"
    "    Damaged data is refused: nothing is written on the standard output.\n"
    "    Exit code 0 on success, 84 on error.\n",
    CODEC_MAX_COMPRESSED_SIZE,
    codec_decompress
};

int main(int argc, char **argv)
{
    return cli_main(&GIANTMAN, argc, argv);
}
