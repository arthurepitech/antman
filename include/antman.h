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
    #define NB_FLAGS 4

typedef struct antman_s {
    giantman_t *g;
    char **file;
    int type_of_file;
} antman_t;

int display_help(void);
int antman(char *filepath, char **av);

void init_structure(antman_t *a, char **av);

char *load_file_in_mem(char const *filepath);
int check_type_of_file(antman_t *a);


/*          COMPRESS FILE TYPES         */
int compress_txt(antman_t *a);
int compress_html(antman_t *a);
int compress_lyr(antman_t *a);
int compress_ppm(antman_t *a);

#endif /* !ANTMAN_H_ */
