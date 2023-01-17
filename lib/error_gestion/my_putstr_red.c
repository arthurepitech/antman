/*
** EPITECH PROJECT, 2023
** Error Gestion
** File description:
** my_putstr_red
*/

#include "../../include/error_gestion.h"

void my_putstr_red(char *str)
{
    my_put_error("\033[1;31m");
    my_put_error(str);
    my_put_error("\033[0m");
}
