/*
** EPITECH PROJECT, 2022
** File Gestion
** File description:
** load_file_in_mem
*/

#include "../../include/antman.h"
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

char *load_file_in_mem(char const *filepath)
{
    int fd = open(filepath, O_RDONLY);
    fd = invalid_open(fd);
    if (fd == -1)
        return NULL;
    char *buffer = malloc(sizeof(char) * 2147479560);
    int size = read(fd, buffer, 2147479560);
    size = invalid_read(size);
    if (size == -1)
        return NULL;
    buffer[size] = '\0';
    return buffer;
}
