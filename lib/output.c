/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Text written with write(2) only: no stdio in the delivered programs
*/

#include <unistd.h>
#include "bytes.h"
#include "output.h"

#define NUMBER_DIGITS 20

/* A short count is retried from where it stopped; an error gives up. */
bool write_all(int fd, const uint8_t *data, size_t size)
{
    ssize_t count = 0;

    while (size > 0) {
        count = write(fd, data, size);
        if (count <= 0)
            return false;
        data += count;
        size -= (size_t)count;
    }
    return true;
}

bool put_text(int fd, const char *text)
{
    return write_all(fd, (const uint8_t *)text, text_length(text));
}

bool put_number(int fd, size_t number)
{
    uint8_t digits[NUMBER_DIGITS];
    size_t start = NUMBER_DIGITS;

    do {
        start--;
        digits[start] = (uint8_t)('0' + number % 10);
        number /= 10;
    } while (number > 0 && start > 0);
    return write_all(fd, digits + start, NUMBER_DIGITS - start);
}
