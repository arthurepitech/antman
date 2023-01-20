/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Unit tests of the whole buffer API and of the container
*/

#include <stdio.h>
#include "helpers.h"

static const char IMAGE[] = "P3\n# two pixels\n2 1\n255\n255 128 0\n0 64 255\n";

Test(codec, round_trips_edge_cases_with_every_type)
{
    uint8_t all[256];
    uint8_t zeros[70000] = {0};
    uint8_t *noise = random_bytes(100000, 11);
    const char *texts[] = {"x", "no newline at the end",
        "caf\xc3\xa9 \xf0\x9f\x8e\xb6\n", "nul\0inside\0\0", "\r\n\r\n"};

    for (int i = 0; i < 256; i++)
        all[i] = (uint8_t)(255 - i);
    for (file_type_t type = FILE_TYPE_TEXT; type <= FILE_TYPE_PPM; type++) {
        assert_round_trip("", 0, type);
        assert_round_trip(all, sizeof(all), type);
        assert_round_trip(zeros, sizeof(zeros), type);
        assert_round_trip(noise, 100000, type);
        for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++)
            assert_round_trip(texts[i], strlen(texts[i]) + (i == 3 ? 9 : 0),
                type);
    }
    free(noise);
}

/* A 32 by 32 gradient, one sample per line like GIMP writes them. */
static byte_buffer_t gradient(void)
{
    byte_buffer_t text;
    char line[16];

    buffer_init(&text);
    buffer_append(&text, (const uint8_t *)"P3\n32 32\n255\n", 13);
    for (int i = 0; i < 32 * 32 * 3; i++) {
        snprintf(line, sizeof(line), "%d\n", (i / 3 % 32 + i / 96) * 4);
        buffer_append(&text, (const uint8_t *)line, strlen(line));
    }
    return text;
}

Test(codec, uses_the_image_model_for_plain_ppm_only)
{
    byte_buffer_t image = gradient();
    byte_buffer_t leading_zero = gradient();

    cr_assert_eq(assert_round_trip(image.data, image.size, FILE_TYPE_PPM),
        MODEL_IMAGE);
    cr_assert_eq(assert_round_trip(image.data, image.size, FILE_TYPE_TEXT),
        MODEL_GENERAL);
    cr_assert_eq(assert_round_trip(image.data, image.size - 10,
        FILE_TYPE_PPM), MODEL_GENERAL, "samples missing");
    leading_zero.data[13] = '0';
    leading_zero.data[14] = '0';
    cr_assert_eq(assert_round_trip(leading_zero.data, leading_zero.size,
        FILE_TYPE_PPM), MODEL_GENERAL, "a sample with leading zeros");
    cr_assert_eq(assert_round_trip(IMAGE, strlen(IMAGE), FILE_TYPE_PPM),
        MODEL_STORED, "too small to gain anything");
    buffer_free(&image);
    buffer_free(&leading_zero);
}

Test(codec, writes_a_header_only_for_an_empty_file)
{
    byte_buffer_t packed = compress_or_fail("", 0, FILE_TYPE_HTML);

    cr_assert_eq(packed.size, CONTAINER_HEADER_SIZE);
    cr_assert_eq(memcmp(packed.data, "ANT\x01\x02\x00", 6), 0);
    buffer_free(&packed);
}

/* Data no model can shrink is stored, with only the 14-byte header added. */
Test(codec, stores_incompressible_data_as_it_is)
{
    uint8_t *noise = random_bytes(200000, 12);
    byte_buffer_t packed = compress_or_fail(noise, 200000, FILE_TYPE_TEXT);

    cr_assert_eq(packed.size, CONTAINER_HEADER_SIZE + 200000);
    cr_assert_eq(packed.data[5], MODEL_STORED);
    cr_assert_eq(assert_round_trip(noise, 200000, FILE_TYPE_PPM),
        MODEL_STORED);
    cr_assert_eq(decompress_status(packed.data, packed.size - 1,
        FILE_TYPE_TEXT), CODEC_TRUNCATED);
    buffer_push(&packed, 0);
    cr_assert_eq(decompress_status(packed.data, packed.size,
        FILE_TYPE_TEXT), CODEC_CORRUPTED);
    packed.size--;
    packed.data[100] ^= 0x40;
    cr_assert_eq(decompress_status(packed.data, packed.size,
        FILE_TYPE_TEXT), CODEC_CHECKSUM);
    buffer_free(&packed);
    free(noise);
}

Test(codec, refuses_files_that_antman_did_not_write)
{
    byte_buffer_t packed = compress_or_fail(IMAGE, strlen(IMAGE),
        FILE_TYPE_PPM);

    cr_assert_eq(decompress_status((const uint8_t *)"", 0, FILE_TYPE_ANY),
        CODEC_NOT_COMPRESSED);
    cr_assert_eq(decompress_status((const uint8_t *)IMAGE, strlen(IMAGE),
        FILE_TYPE_ANY), CODEC_NOT_COMPRESSED);
    packed.data[3] = 2;
    cr_assert_eq(decompress_status(packed.data, packed.size, FILE_TYPE_ANY),
        CODEC_BAD_VERSION);
    packed.data[3] = 1;
    packed.data[5] = 7;
    cr_assert_eq(decompress_status(packed.data, packed.size, FILE_TYPE_ANY),
        CODEC_CORRUPTED);
    buffer_free(&packed);
}

Test(codec, checks_the_type_given_to_giantman)
{
    byte_buffer_t packed = compress_or_fail("hello", 5, FILE_TYPE_HTML);
    byte_buffer_t out;
    codec_info_t info;

    buffer_init(&out);
    cr_assert_eq(codec_decompress(packed.data, packed.size, FILE_TYPE_TEXT,
        &out, &info), CODEC_WRONG_TYPE);
    cr_assert_eq(info.type, FILE_TYPE_HTML);
    cr_assert_eq(decompress_status(packed.data, packed.size, FILE_TYPE_ANY),
        CODEC_OK);
    buffer_free(&packed);
}

Test(codec, refuses_every_truncation)
{
    const char *text = "abracadabra, abracadabra, abracadabra!";
    byte_buffer_t packed = compress_or_fail(text, strlen(text),
        FILE_TYPE_TEXT);

    for (size_t size = 0; size < packed.size; size++)
        cr_assert_neq(decompress_status(packed.data, size, FILE_TYPE_TEXT),
            CODEC_OK, "cut at %zu", size);
    cr_assert_eq(decompress_status(packed.data, packed.size - 1,
        FILE_TYPE_TEXT), CODEC_TRUNCATED);
    buffer_free(&packed);
}

Test(codec, refuses_trailing_bytes_and_wrong_checksums)
{
    byte_buffer_t packed = compress_or_fail(IMAGE, strlen(IMAGE),
        FILE_TYPE_PPM);

    buffer_push(&packed, 0);
    cr_assert_eq(decompress_status(packed.data, packed.size, FILE_TYPE_PPM),
        CODEC_CORRUPTED);
    packed.size--;
    packed.data[10] ^= 1;
    cr_assert_eq(decompress_status(packed.data, packed.size, FILE_TYPE_PPM),
        CODEC_CHECKSUM);
    buffer_free(&packed);
}

Test(codec, refuses_a_payload_for_an_empty_file)
{
    uint8_t packed[CONTAINER_HEADER_SIZE + 5] = "ANT\x01\x01\x00";

    cr_assert_eq(decompress_status(packed, CONTAINER_HEADER_SIZE,
        FILE_TYPE_TEXT), CODEC_OK);
    cr_assert_eq(decompress_status(packed, sizeof(packed), FILE_TYPE_TEXT),
        CODEC_CORRUPTED);
}

Test(codec, refuses_a_size_above_the_limit)
{
    uint8_t packed[CONTAINER_HEADER_SIZE + 5] = "ANT\x01\x01\x00\x01\x00\x00"
        "\x41";

    cr_assert_eq(decompress_status(packed, sizeof(packed), FILE_TYPE_TEXT),
        CODEC_CORRUPTED);
}

Test(container, writes_and_reads_its_fields)
{
    container_header_t header = {FILE_TYPE_PPM, MODEL_IMAGE, 0x01020304u,
        0xA1B2C3D4u};
    container_header_t back;
    uint8_t bytes[CONTAINER_HEADER_SIZE];

    container_write_header(bytes, &header);
    cr_assert_eq(memcmp(bytes, "ANT\x01\x03\x01\x04\x03\x02\x01\xD4\xC3\xB2"
        "\xA1", CONTAINER_HEADER_SIZE), 0);
    cr_assert_eq(container_read_header(bytes, sizeof(bytes), &back),
        CODEC_OK);
    cr_assert_eq(back.original_size, header.original_size);
    cr_assert_eq(back.checksum, header.checksum);
    cr_assert_eq(container_read_header(bytes, 3, &back), CODEC_TRUNCATED);
    cr_assert_eq(container_read_header(bytes, 13, &back), CODEC_TRUNCATED);
    bytes[5] = MODEL_IMAGE;
    bytes[4] = FILE_TYPE_TEXT;
    cr_assert_eq(container_read_header(bytes, sizeof(bytes), &back),
        CODEC_CORRUPTED, "only PPM files use the image model");
    cr_assert_str_eq(file_type_name(FILE_TYPE_HTML), "HTML");
}

Test(codec_status_message, describes_every_status)
{
    for (int status = CODEC_OK; status <= CODEC_CHECKSUM; status++)
        cr_assert_str_neq(codec_status_message((codec_status_t)status),
            "unknown error");
    cr_assert_str_eq(codec_status_message((codec_status_t)99),
        "unknown error");
}
