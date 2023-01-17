/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** check_compression
*/

#include "../../include/giantman.h"

int check_compression(char *initial_content, char *compressed_content)
{
    int initial_len = my_strlen(initial_content);
    int compressed_len = my_strlen(compressed_content);
    int percentage = compressed_len * 100 / initial_len;
    my_put_nbr(100 - percentage);
    my_putstr("%\n");
    return 0;
}
