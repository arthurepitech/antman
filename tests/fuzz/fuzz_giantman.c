/*
** EPITECH PROJECT, 2023
** antman
** File description:
** libFuzzer target: any input given to giantman's decoder. It may be
** refused, it must never crash, and when accepted it must match the size
** and checksum of its header (the decoder checks them itself).
*/

#include <stdlib.h>
#include "codec.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    byte_buffer_t out;
    codec_info_t info;
    codec_status_t status = CODEC_OK;

    buffer_init(&out);
    status = codec_decompress(data, size, FILE_TYPE_ANY, &out, &info);
    if (status != CODEC_OK && out.size != 0)
        abort();
    if (status == CODEC_OK && out.size != info.original_size)
        abort();
    buffer_free(&out);
    return 0;
}
