/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Reading a whole file, writing a whole buffer
*/

#ifndef FILE_IO_H_
    #define FILE_IO_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>
    #include "byte_buffer.h"

/* Returns 0, or an errno value (EFBIG when the file exceeds max_size). */
int read_file(const char *path, size_t max_size, byte_buffer_t *content);
bool write_all(int fd, const uint8_t *data, size_t size);

#endif /* !FILE_IO_H_ */
