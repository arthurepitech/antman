/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Text written with write(2) only: no stdio in the delivered programs
*/

#ifndef OUTPUT_H_
    #define OUTPUT_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>

bool write_all(int fd, const uint8_t *data, size_t size);
bool put_text(int fd, const char *text);
bool put_number(int fd, size_t number);

#endif /* !OUTPUT_H_ */
