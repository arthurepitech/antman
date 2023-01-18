/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** main
*/

#include "../../include/antman.h"

int main(int ac, char **av)
{
    if (my_strcmp("-h", av[1]) == 0 || my_strcmp("--help", av[1]) == 0)
        return display_help();
    if (invalid_nb_args(ac, 3) == 84)
        return 84;
    return antman(av[1], av);
}
