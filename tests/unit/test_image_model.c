/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Unit tests of the image model
*/

#include "helpers.h"
#include "image_model.h"

typedef struct image_s {
    uint32_t width;
    uint32_t height;
    uint32_t maxval;
    uint16_t *samples;
} image_t;

/* Each sample at random, or each pixel among a few colours when given. */
static image_t make_image(uint32_t width, uint32_t height, uint32_t maxval,
    uint64_t seed, uint32_t colours)
{
    size_t pixels = (size_t)width * height;
    image_t image = {width, height, maxval,
        malloc(pixels * 3 * sizeof(uint16_t))};
    uint64_t colour = 0;

    cr_assert_not_null(image.samples);
    for (size_t i = 0; i < pixels; i++) {
        colour = colours == 0 ? 0 : next_random(&seed) % colours;
        for (size_t channel = 0; channel < 3; channel++)
            image.samples[i * 3 + channel] = (uint16_t)((colours == 0
                ? next_random(&seed) : colour * (channel * 40 + 17))
                % (maxval + 1));
    }
    return image;
}

static size_t encode_image(const image_t *image, byte_buffer_t *stream)
{
    image_model_t model;
    range_encoder_t encoder;

    buffer_init(stream);
    rc_encoder_init(&encoder, stream);
    cr_assert_eq(image_model_init(&model, image->width, image->maxval),
        CODEC_OK);
    for (uint32_t y = 0; y < image->height; y++)
        image_encode_row(&model, &encoder,
            image->samples + (size_t)y * image->width * 3);
    image_model_free(&model);
    cr_assert(rc_encoder_finish(&encoder));
    return stream->size;
}

static void assert_image_round_trip(const image_t *image)
{
    byte_buffer_t stream;
    image_model_t model;
    range_decoder_t decoder;
    const uint16_t *row = NULL;
    size_t row_size = (size_t)image->width * 3 * sizeof(uint16_t);

    encode_image(image, &stream);
    cr_assert(rc_decoder_init(&decoder, stream.data, stream.size));
    cr_assert_eq(image_model_init(&model, image->width, image->maxval),
        CODEC_OK);
    for (uint32_t y = 0; y < image->height; y++) {
        cr_assert_eq(image_decode_row(&model, &decoder, &row), CODEC_OK);
        cr_assert_eq(memcmp(row, image->samples + (size_t)y * image->width
            * 3, row_size), 0, "row %u", y);
    }
    cr_assert(rc_decoder_finished(&decoder));
    image_model_free(&model);
    buffer_free(&stream);
}

Test(image_model, round_trips_any_image)
{
    image_t images[] = {
        make_image(1, 1, 255, 1, 0),
        make_image(17, 9, 255, 2, 0),
        make_image(40, 30, 255, 3, 4),
        make_image(8, 8, 1, 4, 0),
        make_image(13, 7, 65535, 5, 0),
        make_image(300, 2, 1000, 6, 0),
        make_image(1, 50, 255, 7, 3),
        make_image(64, 64, 255, 8, 40),
    };

    for (size_t i = 0; i < sizeof(images) / sizeof(images[0]); i++) {
        assert_image_round_trip(&images[i]);
        free(images[i].samples);
    }
}

Test(image_model, codes_flat_and_few_colour_images_in_few_bits)
{
    image_t flat = make_image(64, 64, 255, 8, 1);
    image_t four_colours = make_image(64, 64, 255, 9, 4);
    byte_buffer_t stream;

    cr_assert_lt(encode_image(&flat, &stream), 40);
    buffer_free(&stream);
    /* 4096 pixels picked at random among 4 colours: 2 bits each, 1 KB. */
    cr_assert_lt(encode_image(&four_colours, &stream), 1200);
    buffer_free(&stream);
    free(flat.samples);
    free(four_colours.samples);
}

Test(image_model, refuses_a_value_above_the_maximum)
{
    image_t image = make_image(16, 16, 65535, 10, 0);
    byte_buffer_t stream;
    image_model_t model;
    range_decoder_t decoder;
    const uint16_t *row = NULL;
    codec_status_t status = CODEC_OK;

    encode_image(&image, &stream);
    cr_assert(rc_decoder_init(&decoder, stream.data, stream.size));
    cr_assert_eq(image_model_init(&model, 16, 255), CODEC_OK);
    for (uint32_t y = 0; y < 16 && status == CODEC_OK; y++)
        status = image_decode_row(&model, &decoder, &row);
    cr_assert_neq(status, CODEC_OK);
    image_model_free(&model);
    buffer_free(&stream);
    free(image.samples);
}
