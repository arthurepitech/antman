/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Unit tests of the plain PPM parser
*/

#include "helpers.h"
#include "ppm_layout.h"

static ppm_status_t parse(const char *text, ppm_layout_t *layout)
{
    return ppm_parse((const uint8_t *)text, strlen(text), layout);
}

static void assert_not_canonical(const char *text)
{
    ppm_layout_t layout;

    cr_assert_eq(parse(text, &layout), PPM_NOT_CANONICAL, "%s", text);
}

Test(ppm_parse, splits_samples_separators_and_trailer)
{
    const char *text = "P3\n# a comment\n2 1\n255\n255 0 7\n1\t2  3\n";
    ppm_layout_t layout;
    const uint16_t samples[6] = {255, 0, 7, 1, 2, 3};

    cr_assert_eq(parse(text, &layout), PPM_OK);
    cr_assert_eq(layout.header.width, 2);
    cr_assert_eq(layout.header.height, 1);
    cr_assert_eq(layout.header.maxval, 255);
    cr_assert_eq(layout.header.size, strlen("P3\n# a comment\n2 1\n255"));
    cr_assert_eq(layout.header.sample_count, 6);
    cr_assert_eq(memcmp(layout.samples, samples, sizeof(samples)), 0);
    cr_assert_eq(layout.separators.size, 13);
    cr_assert_eq(memcmp(layout.separators.data, "\n\0 \0 \0\n\0\t\0  \0", 13),
        0);
    cr_assert_eq(layout.trailer, strlen(text) - 1);
    ppm_layout_free(&layout);
}

/* The separators hold only blanks, never a digit of the samples around them. */
Test(ppm_parse, keeps_only_blanks_in_the_separators)
{
    ppm_layout_t layout;

    cr_assert_eq(parse("P3 1 1 65535 65535 1 22", &layout), PPM_OK);
    for (size_t i = 0; i < layout.separators.size; i++)
        cr_assert(layout.separators.data[i] == 0
            || ppm_is_blank(layout.separators.data[i]));
    cr_assert_eq(layout.separators.size, 6);
    ppm_layout_free(&layout);
}

Test(ppm_parse, accepts_a_header_without_magic_number)
{
    ppm_layout_t layout;

    cr_assert_eq(parse("1 1\n255\n1\n2\n3\n", &layout), PPM_OK);
    cr_assert_eq(layout.header.size, 7);
    ppm_layout_free(&layout);
    cr_assert_eq(parse("1 1\r\n# c\r\n255\r\n1\r\n2\r\n3", &layout), PPM_OK);
    cr_assert_eq(layout.trailer, 22);
    ppm_layout_free(&layout);
}

Test(ppm_parse, leaves_unusual_layouts_to_the_general_model)
{
    assert_not_canonical("P6\n1 1\n255\nabc");
    assert_not_canonical("P3\n1 1\n255\n1 2 03\n");
    assert_not_canonical("P3\n1 1\n255\n1 2 256\n");
    assert_not_canonical("P3\n1 1\n255\n1 2\n");
    assert_not_canonical("P3\n1 1\n255\n1 2 # comment\n3\n");
    assert_not_canonical("P3\n1 1\n255\n1,2,3\n");
    assert_not_canonical("P3\n0 1\n255\n");
    assert_not_canonical("P3\n1 1\n0\n0 0 0\n");
    assert_not_canonical("P3\n1 1\n65536\n0 0 0\n");
    assert_not_canonical("P3\n99999999999999999999 1\n255\n0 0 0\n");
    assert_not_canonical("P3\n1 1\n255");
    assert_not_canonical("");
    assert_not_canonical("P");
}

Test(ppm_parse, refuses_more_samples_than_the_file_can_hold)
{
    assert_not_canonical("P3 65535 65535 255 1 2 3");
}

Test(ppm_parse_header, reads_the_fields_after_any_comment)
{
    const char *text = "P3\n# by hand\n640 # width\n480\n#\n65535";
    ppm_header_t header;

    cr_assert(ppm_parse_header((const uint8_t *)text, strlen(text), &header));
    cr_assert_eq(header.width, 640);
    cr_assert_eq(header.height, 480);
    cr_assert_eq(header.maxval, 65535);
    cr_assert_eq(header.size, strlen(text));
    cr_assert_eq(header.sample_count, 640 * 480 * 3);
}

Test(ppm_format_sample, writes_canonical_decimal)
{
    uint8_t digits[PPM_SAMPLE_DIGITS];

    cr_assert_eq(ppm_format_sample(0, digits), 1);
    cr_assert_eq(digits[0], '0');
    cr_assert_eq(ppm_format_sample(65535, digits), 5);
    cr_assert_eq(memcmp(digits, "65535", 5), 0);
    cr_assert_eq(ppm_format_sample(907, digits), 3);
    cr_assert_eq(memcmp(digits, "907", 3), 0);
}
