/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Reading a whole file, with open, read, close and stat only
*/

#ifndef FILE_IO_H_
    #define FILE_IO_H_

    #include <stddef.h>
    #include "byte_buffer.h"

typedef enum read_status_e {
    READ_OK,
    READ_NOT_FOUND,
    READ_IS_DIRECTORY,
    READ_NO_PERMISSION,
    READ_TOO_LARGE,
    READ_NO_MEMORY,
    READ_FAILED
} read_status_t;

read_status_t read_file(const char *path, size_t max_size,
    byte_buffer_t *content);
const char *read_status_message(read_status_t status);

#endif /* !FILE_IO_H_ */
