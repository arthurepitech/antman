/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** invalid_read
*/

#include "../../include/error_gestion.h"
#include "../../include/my.h"
#include <stddef.h>

char *invalid_read(int size)
{
    if (size == -1) {
        my_putstr_red("Can't read the file\n");
        return NULL;
    }
    return 0;
}
