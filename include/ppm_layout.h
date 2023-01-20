/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Splits a plain PPM (P3) file into what the image model needs, the sample
** values, and what must come back byte for byte around them
*/

#ifndef PPM_LAYOUT_H_
    #define PPM_LAYOUT_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>
    #include "byte_buffer.h"

    #define PPM_MAX_VALUE 65535u
    #define PPM_MAX_DIMENSION 65535u
    #define PPM_SAMPLE_DIGITS 5

typedef struct ppm_header_s {
    uint32_t width;
    uint32_t height;
    uint32_t maxval;
    size_t size;
    size_t sample_count;
} ppm_header_t;

/*
** header: up to the last digit of the maximum value, kept as it is.
** separators: the blanks before each sample, each followed by a 0 byte.
** trailer: the offset of whatever follows the last sample.
*/
typedef struct ppm_layout_s {
    ppm_header_t header;
    uint16_t *samples;
    byte_buffer_t separators;
    size_t trailer;
} ppm_layout_t;

typedef enum ppm_status_e {
    PPM_OK,
    PPM_NOT_CANONICAL,
    PPM_NO_MEMORY
} ppm_status_t;

bool ppm_parse_header(const uint8_t *data, size_t size, ppm_header_t *header);
ppm_status_t ppm_parse(const uint8_t *data, size_t size,
    ppm_layout_t *layout);
void ppm_layout_free(ppm_layout_t *layout);
size_t ppm_format_sample(uint32_t value, uint8_t digits[PPM_SAMPLE_DIGITS]);
bool ppm_is_blank(uint8_t byte);

#endif /* !PPM_LAYOUT_H_ */
