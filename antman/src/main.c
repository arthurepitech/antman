/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** main
*/

#include "../../include/antman.h"

int main(int ac, char **av)
{
    if (ac != 2)
        return 84;
    return antman(av[1]);
}
