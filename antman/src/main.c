/*
** EPITECH PROJECT, 2023
** antman
** File description:
** antman: compresses a file, without loss, to the standard output
*/

#include "cli.h"

static const cli_program_t ANTMAN = {
    "antman",
    "USAGE\n"
    "    ./antman file type > compressed_file\n"
    "\n"
    "DESCRIPTION\n"
    "    Compresses file without loss and writes the result on the standard\n"
    "    output. giantman gives the original bytes back.\n"
    "\n"
    "    type  1  text (song lyrics)\n"
    "          2  HTML\n"
    "          3  PPM image (plain P3)\n"
    "\n"
    "    Any file can be compressed with any type: the type only chooses\n"
    "    the model. Exit code 0 on success, 84 on error.\n",
    CODEC_MAX_INPUT_SIZE,
    codec_compress
};

int main(int argc, char **argv)
{
    return cli_main(&ANTMAN, argc, argv);
}
