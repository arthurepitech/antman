/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** error_gestion
*/

#ifndef ERROR_GESTION_H_
    #define ERROR_GESTION_H_

void my_putstr_red(char *str);
void my_put_error(char *str);
int invalid_nb_args(int ac, int need);
char *invalid_read(int size);
char *invalid_open(int fd);

#endif /* !ERROR_GESTION_H_ */
