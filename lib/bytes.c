/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Memory and string helpers written by hand: the subject only authorizes
** open, read, write, close, malloc, free and stat. The Makefiles keep the
** compiler from turning these loops back into calls to memcpy or memset.
*/

#include <stdlib.h>
#include "bytes.h"

void bytes_copy(void *dest, const void *src, size_t size)
{
    uint8_t *to = dest;
    const uint8_t *from = src;

    for (size_t i = 0; i < size; i++)
        to[i] = from[i];
}

/* Copies backwards when the destination starts inside the source. */
void bytes_move(void *dest, const void *src, size_t size)
{
    uint8_t *to = dest;
    const uint8_t *from = src;

    if (to <= from || to >= from + size) {
        bytes_copy(dest, src, size);
        return;
    }
    while (size-- > 0)
        to[size] = from[size];
}

bool bytes_equal(const void *a, const void *b, size_t size)
{
    const uint8_t *left = a;
    const uint8_t *right = b;

    for (size_t i = 0; i < size; i++)
        if (left[i] != right[i])
            return false;
    return true;
}

const uint8_t *bytes_find(const uint8_t *data, uint8_t byte, size_t size)
{
    for (size_t i = 0; i < size; i++)
        if (data[i] == byte)
            return data + i;
    return NULL;
}

uint16_t *alloc_u16_zeroed(size_t count)
{
    uint16_t *values = NULL;

    if (count > SIZE_MAX / sizeof(uint16_t))
        return NULL;
    values = malloc(count > 0 ? count * sizeof(uint16_t) : 1);
    for (size_t i = 0; values != NULL && i < count; i++)
        values[i] = 0;
    return values;
}

uint32_t *alloc_u32_zeroed(size_t count)
{
    uint32_t *values = NULL;

    if (count > SIZE_MAX / sizeof(uint32_t))
        return NULL;
    values = malloc(count > 0 ? count * sizeof(uint32_t) : 1);
    for (size_t i = 0; values != NULL && i < count; i++)
        values[i] = 0;
    return values;
}

size_t text_length(const char *text)
{
    size_t length = 0;

    while (text[length] != '\0')
        length++;
    return length;
}

bool text_equal(const char *a, const char *b)
{
    size_t i = 0;

    while (a[i] != '\0' && a[i] == b[i])
        i++;
    return a[i] == b[i];
}
