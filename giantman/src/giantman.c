/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** giantman
*/

#include "../../include/giantman.h"
#include <stddef.h>

int giantman(char *filepath)
{
    char *initial_content = load_file_in_mem(filepath);
    char *compressed_content = load_file_in_mem("compressed.data");
    if (initial_content == NULL || compressed_content == NULL
        || my_strcmp(initial_content, compressed_content) != 0)
        return 84;
    else
        return check_compression(initial_content, compressed_content);
}
