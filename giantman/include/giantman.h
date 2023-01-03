/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** giantman
*/

#ifndef GIANTMAN_H_
    #define GIANTMAN_H_
    #include "../../include/my.h"

int giantman(char *filepath);
char *load_file_in_mem(char const *filepath);
int check_compression(char *initial_content, char *compressed_content);

#endif /* !GIANTMAN_H_ */
