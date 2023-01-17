/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** antman
*/

#ifndef ANTMAN_H_
    #define ANTMAN_H_
    #include "my.h"
    #include "error_gestion.h"
    #include "giantman.h"

typedef struct antman_s {
    giantman_t *g;
    char **file;
} antman_t;

int antman(char *filepath);
char *load_file_in_mem(char const *filepath);
char *my_putcstr(char *str);

#endif /* !ANTMAN_H_ */
