/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** init_structure
*/

#include "../../include/antman.h"

void init_structure(antman_t *a, char **av)
{
    a->type_of_file = my_getnbr(av[2]);
}
