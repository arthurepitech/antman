/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Memory and string helpers: the subject only authorizes open, read,
** write, close, malloc, free and stat
*/

#ifndef BYTES_H_
    #define BYTES_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>

void bytes_copy(void *dest, const void *src, size_t size);
void bytes_move(void *dest, const void *src, size_t size);
bool bytes_equal(const void *a, const void *b, size_t size);
const uint8_t *bytes_find(const uint8_t *data, uint8_t byte, size_t size);
uint16_t *alloc_u16_zeroed(size_t count);
uint32_t *alloc_u32_zeroed(size_t count);
size_t text_length(const char *text);
bool text_equal(const char *a, const char *b);

#endif /* !BYTES_H_ */
