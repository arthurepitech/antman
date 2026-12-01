/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Property tests: for thousands of generated inputs, decompress(compress(x))
** is x, with each type. The generators aim at the edges of each model:
** random bytes, tiny alphabets, long runs, words, and plain PPM images in
** every layout, valid or slightly broken. Built with AddressSanitizer and
** UBSan. On failure, the input is saved to replay it with antman.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "codec.h"

#define CASES_PER_GENERATOR 400
#define FAILURE_FILE "property_failure.bin"

typedef void (*generator_t)(byte_buffer_t *out, uint64_t *seed);

static uint64_t next_random(uint64_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 7;
    *state ^= *state << 17;
    return *state;
}

static size_t below(uint64_t *seed, size_t limit)
{
    return limit == 0 ? 0 : (size_t)(next_random(seed) % limit);
}

static void push(byte_buffer_t *out, uint8_t byte)
{
    if (!buffer_push(out, byte))
        abort();
}

static void text(byte_buffer_t *out, const char *string)
{
    if (!buffer_append(out, (const uint8_t *)string, strlen(string)))
        abort();
}

/* Sizes favour the small ones, where the edge cases live. */
static size_t some_size(uint64_t *seed, size_t max)
{
    return below(seed, 2) == 0 ? below(seed, 64) : below(seed, max);
}

static void random_bytes(byte_buffer_t *out, uint64_t *seed)
{
    size_t size = some_size(seed, 20000);

    for (size_t i = 0; i < size; i++)
        push(out, (uint8_t)next_random(seed));
}

static void small_alphabet(byte_buffer_t *out, uint64_t *seed)
{
    size_t size = some_size(seed, 60000);
    size_t letters = 1 + below(seed, 4);

    for (size_t i = 0; i < size; i++)
        push(out, (uint8_t)('a' + below(seed, letters)));
}

static void runs(byte_buffer_t *out, uint64_t *seed)
{
    size_t count = below(seed, 40);
    size_t length = 0;
    uint8_t byte = 0;

    for (size_t i = 0; i < count; i++) {
        length = below(seed, 2) == 0 ? below(seed, 8) : below(seed, 3000);
        byte = (uint8_t)next_random(seed);
        for (size_t j = 0; j < length; j++)
            push(out, byte);
    }
}

static void words(byte_buffer_t *out, uint64_t *seed)
{
    static const char *dictionary[] = {"the ", "small ", "things ", "\n",
        "<div class=\"a\">", "</div>", "caf\xc3\xa9 ", "\xf0\x9f\x90\x9c",
        "\r\n", "\0", "\t", "giant ", ", ", "."};
    size_t count = some_size(seed, 5000);
    const char *word = NULL;

    for (size_t i = 0; i < count; i++) {
        word = dictionary[below(seed,
            sizeof(dictionary) / sizeof(dictionary[0]))];
        if (*word == '\0')
            push(out, 0);
        else
            text(out, word);
    }
}

static const char *some_blank(uint64_t *seed)
{
    static const char *blanks[] = {"\n", " ", "\r\n", "\t", "  ", "\n\n",
        " \n", "\v", "\f"};

    return blanks[below(seed, sizeof(blanks) / sizeof(blanks[0]))];
}

static void ppm_header(byte_buffer_t *out, uint64_t *seed, uint32_t width,
    uint32_t height, uint32_t maxval)
{
    char numbers[64];

    if (below(seed, 4) != 0)
        text(out, "P3");
    if (below(seed, 3) == 0)
        text(out, "\n# made by the property tests");
    snprintf(numbers, sizeof(numbers), "%s%u %u%s%u",
        out->size > 0 ? "\n" : "", width, height, some_blank(seed), maxval);
    text(out, numbers);
}

static uint32_t some_sample(uint64_t *seed, uint32_t maxval, uint32_t left,
    uint32_t above)
{
    switch (below(seed, 4)) {
    case 0:
        return left;
    case 1:
        return above;
    case 2:
        return (uint32_t)below(seed, (size_t)maxval + 1);
    default:
        return (left + 1) % (maxval + 1);
    }
}

/* A valid plain PPM: flat areas, copies, noise, and any blank layout. */
static void ppm_image(byte_buffer_t *out, uint64_t *seed)
{
    static const uint32_t maxvals[] = {255, 255, 1, 15, 1000, 65535};
    uint32_t width = 1 + (uint32_t)below(seed, 40);
    uint32_t height = 1 + (uint32_t)below(seed, 30);
    uint32_t maxval = maxvals[below(seed, 6)];
    size_t count = (size_t)width * height * 3;
    uint32_t *values = calloc(count, sizeof(uint32_t));
    const char *blank = some_blank(seed);
    char number[16];

    if (values == NULL)
        abort();
    ppm_header(out, seed, width, height, maxval);
    for (size_t i = 0; i < count; i++) {
        values[i] = some_sample(seed, maxval, i >= 3 ? values[i - 3] : 0,
            i >= (size_t)width * 3 ? values[i - width * 3] : 0);
        if (below(seed, 8) == 0)
            blank = some_blank(seed);
        snprintf(number, sizeof(number), "%s%u", blank, values[i]);
        text(out, number);
    }
    if (below(seed, 2) == 0)
        text(out, some_blank(seed));
    free(values);
}

/* A valid image with one change that the image model cannot take. */
static void broken_ppm(byte_buffer_t *out, uint64_t *seed)
{
    static const char *damage[] = {"0", "#", "99999", "-", "x", ""};
    size_t at = 0;

    ppm_image(out, seed);
    at = below(seed, out->size + 1);
    switch (below(seed, 3)) {
    case 0:
        out->size = at;
        break;
    case 1:
        out->data[at < out->size ? at : 0] = (uint8_t)next_random(seed);
        break;
    default:
        text(out, damage[below(seed, 6)]);
    }
}

static void save_failure(const byte_buffer_t *input)
{
    FILE *file = fopen(FAILURE_FILE, "wb");

    if (file != NULL) {
        fwrite(input->data, 1, input->size, file);
        fclose(file);
    }
}

static bool round_trips(const byte_buffer_t *input, file_type_t type)
{
    byte_buffer_t packed;
    byte_buffer_t back;
    codec_info_t info;
    bool same = false;

    buffer_init(&packed);
    buffer_init(&back);
    if (codec_compress(input->data, input->size, type, &packed, &info)
        == CODEC_OK && codec_decompress(packed.data, packed.size, type, &back,
        &info) == CODEC_OK)
        same = back.size == input->size && (input->size == 0
            || memcmp(back.data, input->data, input->size) == 0);
    buffer_free(&packed);
    buffer_free(&back);
    return same;
}

static unsigned long check(const char *name, generator_t generate,
    uint64_t seed)
{
    byte_buffer_t input;
    uint64_t case_seed = 0;

    for (int i = 0; i < CASES_PER_GENERATOR; i++) {
        case_seed = next_random(&seed);
        buffer_init(&input);
        generate(&input, &case_seed);
        for (file_type_t type = FILE_TYPE_TEXT; type <= FILE_TYPE_PPM;
            type++) {
            if (round_trips(&input, type))
                continue;
            save_failure(&input);
            fprintf(stderr, "%s: case %d (%zu bytes, type %d) does not "
                "round trip, saved to " FAILURE_FILE "\n", name, i,
                input.size, (int)type);
            exit(1);
        }
        buffer_free(&input);
    }
    return CASES_PER_GENERATOR * 3;
}

/* The parser must take every valid layout: the image model is used. */
static unsigned long check_model_choice(uint64_t seed)
{
    byte_buffer_t input;
    byte_buffer_t packed;
    codec_info_t info;

    for (int i = 0; i < CASES_PER_GENERATOR; i++) {
        buffer_init(&input);
        buffer_init(&packed);
        ppm_image(&input, &seed);
        if (codec_compress(input.data, input.size, FILE_TYPE_PPM, &packed,
            &info) != CODEC_OK || info.model == MODEL_GENERAL) {
            save_failure(&input);
            fprintf(stderr, "PPM images: case %d left to the general model, "
                "saved to " FAILURE_FILE "\n", i);
            exit(1);
        }
        buffer_free(&input);
        buffer_free(&packed);
    }
    return CASES_PER_GENERATOR;
}

int main(void)
{
    unsigned long checks = check("random bytes", random_bytes, 1)
        + check("small alphabet", small_alphabet, 2)
        + check("runs", runs, 3)
        + check("words", words, 4)
        + check("PPM images", ppm_image, 5)
        + check("broken PPM images", broken_ppm, 6);
    unsigned long choices = check_model_choice(7);

    printf("property: %lu round trips over 6 generators, all identical; "
        "%lu valid images all read by the image model\n", checks, choices);
    return 0;
}
