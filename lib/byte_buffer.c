/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Growable array of bytes
*/

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "byte_buffer.h"

#define MIN_CAPACITY 64

void buffer_init(byte_buffer_t *buffer)
{
    buffer->data = NULL;
    buffer->size = 0;
    buffer->capacity = 0;
}

void buffer_free(byte_buffer_t *buffer)
{
    free(buffer->data);
    buffer_init(buffer);
}

/* Doubles the capacity, so that appending n bytes one by one costs O(n). */
bool buffer_reserve(byte_buffer_t *buffer, size_t extra)
{
    size_t needed = buffer->size + extra;
    size_t capacity = buffer->capacity < MIN_CAPACITY
        ? MIN_CAPACITY : buffer->capacity;
    uint8_t *grown = NULL;

    if (extra > SIZE_MAX - buffer->size)
        return false;
    if (needed <= buffer->capacity)
        return true;
    while (capacity < needed)
        capacity = capacity > SIZE_MAX / 2 ? needed : capacity * 2;
    grown = realloc(buffer->data, capacity);
    if (grown == NULL)
        return false;
    buffer->data = grown;
    buffer->capacity = capacity;
    return true;
}

bool buffer_append(byte_buffer_t *buffer, const uint8_t *data, size_t size)
{
    if (size == 0)
        return true;
    if (!buffer_reserve(buffer, size))
        return false;
    memcpy(buffer->data + buffer->size, data, size);
    buffer->size += size;
    return true;
}
