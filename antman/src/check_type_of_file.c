/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** check_type_of_file
*/

#include "../../include/antman.h"

int check_type_of_file(antman_t *a)
{
    int valid_file = 0;
    char *types[NB_FLAGS] = {"html", "lyr", "ppm", "txt"};
    int (*check_type[NB_FLAGS])(antman_t *a) =
        {compress_html, compress_lyr, compress_ppm, compress_txt};
    for (int i = 0; i < NB_FLAGS; i++) {
        if (my_strcmp(a->file[1], types[i]) == 0 && a->type_of_file - 1 == i) {
            check_type[i](a);
            valid_file = 1;
            return 0;
        }
    }
    if (valid_file == 0) {
        my_putstr_red("File type not supported for compression\n");
        my_putstr_red("Check list of supported files with --help\n");
        return 84;
    }
    return 0;
}
