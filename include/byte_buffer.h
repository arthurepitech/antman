/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Growable array of bytes
*/

#ifndef BYTE_BUFFER_H_
    #define BYTE_BUFFER_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>

typedef struct byte_buffer_s {
    uint8_t *data;
    size_t size;
    size_t capacity;
} byte_buffer_t;

void buffer_init(byte_buffer_t *buffer);
void buffer_free(byte_buffer_t *buffer);
bool buffer_reserve(byte_buffer_t *buffer, size_t extra);
bool buffer_append(byte_buffer_t *buffer, const uint8_t *data, size_t size);

static inline bool buffer_push(byte_buffer_t *buffer, uint8_t byte)
{
    if (buffer->size == buffer->capacity && !buffer_reserve(buffer, 1))
        return false;
    buffer->data[buffer->size] = byte;
    buffer->size++;
    return true;
}

#endif /* !BYTE_BUFFER_H_ */
