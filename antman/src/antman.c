/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** antman
*/

#include "../../include/antman.h"
#include <stddef.h>

int antman(char *filepath)
{
    char *content = load_file_in_mem(filepath);
    if (content == NULL)
        return 84;
    char **file = my_str_to_word_array(filepath, '.');
    my_show_word_array(file);
    my_putstr(file[1]);
    // my_putstr(my_putcstr(content));
    return 0;
}
