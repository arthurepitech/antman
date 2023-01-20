/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Feeds damaged copies of compressed files to giantman's decoder, in
** memory. Built with AddressSanitizer and UBSan: any out of bounds access,
** overflow or undefined behaviour aborts the run. A damaged copy must be
** refused, or give back exactly the original bytes. The damage is
** deterministic, so that a failure replays.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "codec.h"
#include "file_io.h"

#define TRUNCATIONS 300
#define MUTATIONS 1500
#define HEADER_ZONE (CONTAINER_HEADER_SIZE + 48)

typedef struct sample_s {
    const char *path;
    const uint8_t *original;
    size_t original_size;
    file_type_t type;
} sample_t;

static uint64_t random_state = 0x9e3779b97f4a7c15ULL;

static uint64_t next_random(void)
{
    random_state ^= random_state << 13;
    random_state ^= random_state >> 7;
    random_state ^= random_state << 17;
    return random_state;
}

static file_type_t type_of(const char *path)
{
    const char *dot = strrchr(path, '.');

    if (dot != NULL && strcmp(dot, ".ppm") == 0)
        return FILE_TYPE_PPM;
    if (dot != NULL && strcmp(dot, ".html") == 0)
        return FILE_TYPE_HTML;
    return FILE_TYPE_TEXT;
}

static void decompress_damaged(const sample_t *sample, const uint8_t *data,
    size_t size, const char *damage)
{
    byte_buffer_t out;
    codec_info_t info;
    codec_status_t status = CODEC_OK;

    buffer_init(&out);
    status = codec_decompress(data, size, sample->type, &out, &info);
    if (status == CODEC_OK && (out.size != sample->original_size
        || (out.size > 0
        && memcmp(out.data, sample->original, out.size) != 0))) {
        fprintf(stderr, "%s: %s accepted with different bytes\n",
            sample->path, damage);
        exit(1);
    }
    if (status != CODEC_OK && out.size != 0) {
        fprintf(stderr, "%s: %s refused but left output\n", sample->path,
            damage);
        exit(1);
    }
    buffer_free(&out);
}

static unsigned long truncate_all(const sample_t *sample,
    const byte_buffer_t *packed)
{
    size_t step = packed->size / TRUNCATIONS + 1;
    unsigned long cases = 0;

    for (size_t size = 0; size < packed->size; size += step) {
        decompress_damaged(sample, packed->data, size, "a truncated copy");
        cases++;
    }
    return cases;
}

/* Half of the damage lands in the header and the start of the stream. */
static void damage(uint8_t *copy, size_t size)
{
    size_t flips = 1 + next_random() % 8;
    size_t zone = 0;

    for (size_t i = 0; i < flips; i++) {
        zone = next_random() % 2 == 0 && size > HEADER_ZONE
            ? HEADER_ZONE : size;
        copy[next_random() % zone] = (uint8_t)next_random();
    }
}

static unsigned long mutate_all(const sample_t *sample,
    const byte_buffer_t *packed)
{
    uint8_t *copy = malloc(packed->size);
    unsigned long cases = 0;

    if (copy == NULL)
        return 0;
    for (int i = 0; i < MUTATIONS; i++) {
        memcpy(copy, packed->data, packed->size);
        damage(copy, packed->size);
        decompress_damaged(sample, copy, packed->size, "a damaged copy");
        cases++;
    }
    free(copy);
    return cases;
}

static unsigned long damage_sample(const char *path)
{
    byte_buffer_t original;
    byte_buffer_t packed;
    codec_info_t info;
    sample_t sample = {path, NULL, 0, type_of(path)};
    unsigned long cases = 0;

    if (read_file(path, CODEC_MAX_INPUT_SIZE, &original) != 0) {
        fprintf(stderr, "%s: cannot read the file\n", path);
        exit(1);
    }
    buffer_init(&packed);
    if (codec_compress(original.data, original.size, sample.type, &packed,
        &info) != CODEC_OK) {
        fprintf(stderr, "%s: cannot compress the file\n", path);
        exit(1);
    }
    sample.original = original.data;
    sample.original_size = original.size;
    decompress_damaged(&sample, packed.data, packed.size, "the intact copy");
    cases = 1 + truncate_all(&sample, &packed) + mutate_all(&sample, &packed);
    buffer_free(&original);
    buffer_free(&packed);
    return cases;
}

int main(int argc, char **argv)
{
    unsigned long cases = 0;

    for (int i = 1; i < argc; i++)
        cases += damage_sample(argv[i]);
    printf("robustness: %lu damaged inputs from %d files, no crash, "
        "no wrong output\n", cases, argc - 1);
    return 0;
}
