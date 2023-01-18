/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** antman
*/

#include "../../include/antman.h"
#include <stddef.h>
#include <stdlib.h>

int antman(char *filepath, char **av)
{
    antman_t *a = malloc(sizeof(antman_t));
    init_structure(a, av);
    char *content = load_file_in_mem(filepath);
    if (content == NULL)
        return 84;
    a->file = my_str_to_word_array(filepath, '.');
    if (a->file[1] == NULL) {
        my_putstr_red("File type not supported for compression\n");
        my_putstr_red("Check list of supported files with --help\n");
        return 84;
    }
    check_type_of_file(a);
    free(a);
    return 0;
}
