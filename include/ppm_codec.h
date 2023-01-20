/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Image mode: the header, the separators and the trailer of a P3 file go
** through the general model, its samples through the image model
*/

#ifndef PPM_CODEC_H_
    #define PPM_CODEC_H_

    #include <stddef.h>
    #include <stdint.h>
    #include "byte_buffer.h"
    #include "codec_status.h"
    #include "ppm_layout.h"
    #include "range_coder.h"

codec_status_t ppm_encode(range_encoder_t *rc, const uint8_t *data,
    size_t size, const ppm_layout_t *layout);
codec_status_t ppm_decode(range_decoder_t *rc, size_t size,
    byte_buffer_t *out);

#endif /* !PPM_CODEC_H_ */
