/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Plain PPM (P3) parsing. Only a layout that can be written back exactly is
** accepted: samples in canonical decimal (no leading zero), not above the
** maximum value, separated by blanks. Anything else is left to the general
** model, so that every file still comes back byte for byte.
*/

#include <stdlib.h>
#include "ppm_layout.h"

bool ppm_is_blank(uint8_t byte)
{
    return byte == ' ' || byte == '\t' || byte == '\n' || byte == '\v'
        || byte == '\f' || byte == '\r';
}

static bool is_digit(uint8_t byte)
{
    return byte >= '0' && byte <= '9';
}

/* Blanks and comments, which run from '#' to the end of the line. */
static size_t skip_blanks(const uint8_t *data, size_t size, size_t pos)
{
    while (pos < size) {
        if (ppm_is_blank(data[pos])) {
            pos++;
            continue;
        }
        if (data[pos] != '#')
            break;
        while (pos < size && data[pos] != '\n')
            pos++;
    }
    return pos;
}

static bool read_number(const uint8_t *data, size_t size, size_t *pos,
    uint32_t max, uint32_t *value)
{
    size_t start = *pos;

    *value = 0;
    while (*pos < size && is_digit(data[*pos])) {
        *value = *value * 10 + (uint32_t)(data[*pos] - '0');
        if (*value > max)
            return false;
        (*pos)++;
    }
    return *pos > start;
}

/* The "P3" magic number is optional: some of the files we get lack it. */
bool ppm_parse_header(const uint8_t *data, size_t size, ppm_header_t *header)
{
    size_t pos = 0;
    uint32_t *fields[3] = {&header->width, &header->height, &header->maxval};
    uint32_t limits[3] = {PPM_MAX_DIMENSION, PPM_MAX_DIMENSION,
        PPM_MAX_VALUE};
    uint64_t count = 0;

    if (size > 0 && data[0] == 'P') {
        if (size < 2 || data[1] != '3')
            return false;
        pos = 2;
    }
    for (int i = 0; i < 3; i++) {
        pos = skip_blanks(data, size, pos);
        if (!read_number(data, size, &pos, limits[i], fields[i])
            || *fields[i] == 0)
            return false;
    }
    count = (uint64_t)header->width * header->height * 3;
    if (count > SIZE_MAX / sizeof(uint16_t))
        return false;
    header->size = pos;
    header->sample_count = (size_t)count;
    return true;
}

static bool read_sample(const uint8_t *data, size_t size, size_t *pos,
    uint32_t maxval, uint16_t *sample)
{
    uint32_t value = 0;

    if (*pos + 1 < size && data[*pos] == '0' && is_digit(data[*pos + 1]))
        return false;
    if (!read_number(data, size, pos, maxval, &value))
        return false;
    *sample = (uint16_t)value;
    return true;
}

static ppm_status_t read_samples(const uint8_t *data, size_t size,
    ppm_layout_t *layout)
{
    size_t pos = layout->header.size;
    size_t start = 0;

    for (size_t i = 0; i < layout->header.sample_count; i++) {
        start = pos;
        while (pos < size && ppm_is_blank(data[pos]))
            pos++;
        if (pos == start)
            return PPM_NOT_CANONICAL;
        if (!buffer_append(&layout->separators, data + start, pos - start)
            || !buffer_push(&layout->separators, 0))
            return PPM_NO_MEMORY;
        if (!read_sample(data, size, &pos, layout->header.maxval,
            &layout->samples[i]))
            return PPM_NOT_CANONICAL;
    }
    layout->trailer = pos;
    return PPM_OK;
}

ppm_status_t ppm_parse(const uint8_t *data, size_t size,
    ppm_layout_t *layout)
{
    ppm_status_t status = PPM_OK;

    layout->samples = NULL;
    buffer_init(&layout->separators);
    if (!ppm_parse_header(data, size, &layout->header))
        return PPM_NOT_CANONICAL;
    if (layout->header.sample_count > (size - layout->header.size) / 2)
        return PPM_NOT_CANONICAL;
    layout->samples = malloc(layout->header.sample_count * sizeof(uint16_t));
    if (layout->samples == NULL)
        return PPM_NO_MEMORY;
    status = read_samples(data, size, layout);
    if (status != PPM_OK)
        ppm_layout_free(layout);
    return status;
}

void ppm_layout_free(ppm_layout_t *layout)
{
    free(layout->samples);
    layout->samples = NULL;
    buffer_free(&layout->separators);
}

size_t ppm_format_sample(uint32_t value, uint8_t digits[PPM_SAMPLE_DIGITS])
{
    uint8_t reversed[PPM_SAMPLE_DIGITS];
    size_t count = 0;

    do {
        reversed[count] = (uint8_t)('0' + value % 10);
        value /= 10;
        count++;
    } while (value > 0 && count < PPM_SAMPLE_DIGITS);
    for (size_t i = 0; i < count; i++)
        digits[i] = reversed[count - 1 - i];
    return count;
}
