/*
** EPITECH PROJECT, 2022
** my_str_to_word_array.c
** File description:
** Day08
*/

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../include/my.h"

char **my_str_to_word_array(char *str, char c)
{
    char **array = malloc(sizeof(char *) * my_strlen(str) + 1);
    int x = 0;
    int y = 0;
    array[0] = malloc(sizeof(char) * my_strlen(str) + 1);
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] == c) {
            array[x][y] = '\0';
            x++;
            y = 0;
            array[x] = malloc(sizeof(char) * my_strlen(str) + 1);
        } else {
            array[x][y] = str[i];
            y++;
        }
    }
    array[x][y] = '\0';
    array[x + 1] = NULL;
    return array;
}
