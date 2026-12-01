/*
** EPITECH PROJECT, 2023
** antman
** File description:
** General model: LZ77 (repeats become references to earlier bytes), with
** every decision coded by the adaptive range coder
*/

#ifndef LZ_MODEL_H_
    #define LZ_MODEL_H_

    #include <stddef.h>
    #include <stdint.h>
    #include "byte_buffer.h"
    #include "codec_status.h"
    #include "range_coder.h"

codec_status_t lz_encode(range_encoder_t *rc, const uint8_t *data,
    size_t size);
codec_status_t lz_decode(range_decoder_t *rc, byte_buffer_t *out,
    size_t size);

#endif /* !LZ_MODEL_H_ */
