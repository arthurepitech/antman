/*
** EPITECH PROJECT, 2023
** antman
** File description:
** The 14 byte header of a compressed file (all numbers little endian):
**   0  "ANT" then the format version (1)
**   4  file type given to antman (1 text, 2 HTML, 3 PPM)
**   5  model used (0 general, 1 image, 2 stored as it is)
**   6  original size (32 bits)
**  10  CRC-32 of the original bytes
**  14  range coder stream, or the original bytes when stored
*/

#ifndef CONTAINER_H_
    #define CONTAINER_H_

    #include <stddef.h>
    #include <stdint.h>
    #include "codec_status.h"

    #define CONTAINER_HEADER_SIZE 14
    #define CONTAINER_VERSION 1

typedef enum file_type_e {
    FILE_TYPE_ANY = 0,
    FILE_TYPE_TEXT = 1,
    FILE_TYPE_HTML = 2,
    FILE_TYPE_PPM = 3
} file_type_t;

typedef enum model_kind_e {
    MODEL_GENERAL = 0,
    MODEL_IMAGE = 1,
    MODEL_STORED = 2
} model_kind_t;

typedef struct container_header_s {
    file_type_t type;
    model_kind_t model;
    uint32_t original_size;
    uint32_t checksum;
} container_header_t;

void container_write_header(uint8_t out[CONTAINER_HEADER_SIZE],
    const container_header_t *header);
codec_status_t container_read_header(const uint8_t *data, size_t size,
    container_header_t *header);
const char *file_type_name(file_type_t type);

#endif /* !CONTAINER_H_ */
