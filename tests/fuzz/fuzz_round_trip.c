/*
** EPITECH PROJECT, 2023
** antman
** File description:
** libFuzzer target: any input, compressed with each type then
** decompressed, must come back byte for byte.
*/

#include <stdlib.h>
#include <string.h>
#include "codec.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

static void round_trip(const uint8_t *data, size_t size, file_type_t type)
{
    byte_buffer_t packed;
    byte_buffer_t back;
    codec_info_t info;

    buffer_init(&packed);
    buffer_init(&back);
    if (codec_compress(data, size, type, &packed, &info) != CODEC_OK
        || codec_decompress(packed.data, packed.size, type, &back, &info)
        != CODEC_OK || back.size != size
        || (size > 0 && memcmp(back.data, data, size) != 0))
        abort();
    buffer_free(&packed);
    buffer_free(&back);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    for (file_type_t type = FILE_TYPE_TEXT; type <= FILE_TYPE_PPM; type++)
        round_trip(data, size, type);
    return 0;
}
