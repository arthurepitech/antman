/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** invalid_open
*/

#include "../../include/error_gestion.h"
#include "../../include/my.h"
#include <stddef.h>

int invalid_open(int fd)
{
    if (fd == -1) {
        my_putstr_red("Invalid filepath, can't open the file\n");
        return -1;
    }
    return fd;
}
