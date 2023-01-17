/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** my_put_error
*/

#include "../../include/my.h"
#include <unistd.h>

void my_put_error(char *str)
{
    write(2, str, my_strlen(str));
}
