/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Outcome of every compression and decompression step
*/

#ifndef CODEC_STATUS_H_
    #define CODEC_STATUS_H_

typedef enum codec_status_e {
    CODEC_OK,
    CODEC_NO_MEMORY,
    CODEC_TOO_LARGE,
    CODEC_NOT_COMPRESSED,
    CODEC_BAD_VERSION,
    CODEC_WRONG_TYPE,
    CODEC_TRUNCATED,
    CODEC_CORRUPTED,
    CODEC_CHECKSUM
} codec_status_t;

const char *codec_status_message(codec_status_t status);

#endif /* !CODEC_STATUS_H_ */
