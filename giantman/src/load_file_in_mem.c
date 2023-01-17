/*
** EPITECH PROJECT, 2022
** File Gestion
** File description:
** load_file_in_mem
*/

#include "../../include/giantman.h"
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

char *load_file_in_mem(char const *filepath)
{
    int fd = open(filepath, O_RDONLY);
    if (invalid_open(fd) == NULL)
        return NULL;
    char *buffer = malloc(sizeof(char) * 2147479560);
    int size = read(fd, buffer, 2147479560);
    if (invalid_read(size) == NULL)
        return NULL;
    buffer[size] = '\0';
    return buffer;
}
