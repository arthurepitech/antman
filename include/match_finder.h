/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Finds earlier occurrences of the bytes at a position (hash chains)
*/

#ifndef MATCH_FINDER_H_
    #define MATCH_FINDER_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>

    #define MATCH_MIN 3
    #define MATCH_MAX 274

typedef struct match_s {
    size_t length;
    size_t distance;
} match_t;

typedef struct match_finder_s {
    const uint8_t *data;
    size_t size;
    size_t next;
    uint32_t *head;
    uint32_t *chain;
    size_t window_mask;
} match_finder_t;

bool match_finder_init(match_finder_t *finder, const uint8_t *data,
    size_t size);
void match_finder_free(match_finder_t *finder);
void match_finder_skip_to(match_finder_t *finder, size_t position);
match_t match_finder_find(match_finder_t *finder, size_t position);
size_t match_length(const uint8_t *data, size_t position, size_t distance,
    size_t limit);

#endif /* !MATCH_FINDER_H_ */
