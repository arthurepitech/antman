/*
** EPITECH PROJECT, 2023
** giantman
** File description:
** main
*/

#include "../../include/giantman.h"

int main(int ac, char **av)
{
    if (invalid_nb_args(ac, 2) == 84)
        return 84;
    return giantman(av[1]);
}
