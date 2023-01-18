/*
** EPITECH PROJECT, 2023
** Error Gestion
** File description:
** invalid_nb_args
*/

#include "../../include/error_gestion.h"

int invalid_nb_args(int ac, int need)
{
    if (ac != need) {
        my_putstr_red("Invalid number of arguments, check --help\n");
        return 84;
    }
    return 0;
}
