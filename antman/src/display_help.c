/*
** EPITECH PROJECT, 2023
** Antman
** File description:
** display_help
*/

#include "../../include/antman.h"

int display_help(void)
{
    my_putstr("USAGE\n");
    my_putstr("\t./antman file [type_of_file]\n");
    my_putstr("DESCRIPTION\n");
    my_putstr("\tfile\t\tpath to file to be compressed\n");
    my_putstr("\ttype_of_file\t1 for the compression of html files\n");
    my_putstr("\t\t\t2 for the compression of lyr files\n");
    my_putstr("\t\t\t3 for the compression of ppm files\n");
    my_putstr("\t\t\t4 for the compression of txt files\n");
    return 0;
}
