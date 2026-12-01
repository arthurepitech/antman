/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Hash chains: head[] holds the last position of each 3 byte hash, chain[]
** links every position to the previous one with the same hash. Positions
** are stored plus one, so that zero means "none".
*/

#include <stdlib.h>
#include "bytes.h"
#include "match_finder.h"

#define HASH_BITS 16
#define WINDOW_BITS 24
#define MAX_CANDIDATES 96
#define GOOD_ENOUGH 160

static uint32_t hash3(const uint8_t *bytes)
{
    uint32_t value = (uint32_t)bytes[0] << 16 | (uint32_t)bytes[1] << 8
        | bytes[2];

    return (value * 2654435761u) >> (32 - HASH_BITS);
}

/* The chain is a ring as long as the window, never longer than the input. */
bool match_finder_init(match_finder_t *finder, const uint8_t *data,
    size_t size)
{
    size_t window = 1;

    while (window < size && window < ((size_t)1 << WINDOW_BITS))
        window <<= 1;
    finder->data = data;
    finder->size = size;
    finder->next = 0;
    finder->window_mask = window - 1;
    finder->head = alloc_u32_zeroed((size_t)1 << HASH_BITS);
    finder->chain = alloc_u32_zeroed(window);
    if (finder->head == NULL || finder->chain == NULL) {
        match_finder_free(finder);
        return false;
    }
    return true;
}

void match_finder_free(match_finder_t *finder)
{
    free(finder->head);
    free(finder->chain);
    finder->head = NULL;
    finder->chain = NULL;
}

static void insert(match_finder_t *finder, size_t position)
{
    uint32_t hash = 0;

    if (position + MATCH_MIN > finder->size)
        return;
    hash = hash3(finder->data + position);
    finder->chain[position & finder->window_mask] = finder->head[hash];
    finder->head[hash] = (uint32_t)(position + 1);
}

/* Records every position before the given one, so that it can be matched. */
void match_finder_skip_to(match_finder_t *finder, size_t position)
{
    while (finder->next < position) {
        insert(finder, finder->next);
        finder->next++;
    }
}

size_t match_length(const uint8_t *data, size_t position, size_t distance,
    size_t limit)
{
    const uint8_t *earlier = data + position - distance;
    size_t length = 0;

    while (length < limit && earlier[length] == data[position + length])
        length++;
    return length;
}

static match_t longest_match(const match_finder_t *finder, size_t position,
    size_t limit)
{
    match_t best = {0, 0};
    uint32_t candidate = finder->head[hash3(finder->data + position)];
    size_t distance = 0;
    size_t length = 0;

    for (int tries = 0; candidate != 0 && tries < MAX_CANDIDATES; tries++) {
        distance = position - (candidate - 1);
        if (distance > finder->window_mask)
            break;
        if (finder->data[position - distance + best.length]
            == finder->data[position + best.length]) {
            length = match_length(finder->data, position, distance, limit);
            if (length > best.length)
                best = (match_t){length, distance};
            if (length >= limit || length >= GOOD_ENOUGH)
                break;
        }
        candidate = finder->chain[(candidate - 1) & finder->window_mask];
    }
    return best;
}

/*
** Longest earlier match for the bytes at position, among the most recent
** candidates; position must not be before the next one to record, and
** becomes recorded.
*/
match_t match_finder_find(match_finder_t *finder, size_t position)
{
    match_t best = {0, 0};
    size_t limit = 0;

    if (position < finder->next || position >= finder->size)
        return best;
    match_finder_skip_to(finder, position);
    limit = finder->size - position;
    if (limit > MATCH_MAX)
        limit = MATCH_MAX;
    if (limit >= MATCH_MIN)
        best = longest_match(finder, position, limit);
    insert(finder, position);
    finder->next = position + 1;
    return best;
}
