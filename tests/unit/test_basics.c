/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Unit tests of the byte buffer, the CRC-32 and the file reader
*/

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>
#include "crc32.h"
#include "file_io.h"
#include "helpers.h"

Test(byte_buffer, grows_while_keeping_its_content)
{
    byte_buffer_t buffer;

    buffer_init(&buffer);
    for (int i = 0; i < 10000; i++)
        cr_assert(buffer_push(&buffer, (uint8_t)i));
    cr_assert(buffer_append(&buffer, (const uint8_t *)"end", 3));
    cr_assert_eq(buffer.size, 10003);
    cr_assert_geq(buffer.capacity, buffer.size);
    cr_assert_eq(buffer.data[9999], (uint8_t)9999);
    cr_assert_eq(memcmp(buffer.data + 10000, "end", 3), 0);
    buffer_free(&buffer);
    cr_assert_null(buffer.data);
    cr_assert_eq(buffer.size, 0);
}

Test(byte_buffer, refuses_a_size_that_overflows)
{
    byte_buffer_t buffer;

    buffer_init(&buffer);
    cr_assert(buffer_push(&buffer, 1));
    cr_assert_not(buffer_reserve(&buffer, SIZE_MAX));
    cr_assert_eq(buffer.size, 1);
    cr_assert(buffer_append(&buffer, NULL, 0));
    buffer_free(&buffer);
}

Test(crc32, matches_the_standard_check_values)
{
    cr_assert_eq(crc32_compute(NULL, 0), 0);
    cr_assert_eq(crc32_compute((const uint8_t *)"123456789", 9), 0xCBF43926u);
    cr_assert_eq(crc32_compute((const uint8_t *)"a", 1), 0xE8B7BE43u);
    cr_assert_eq(crc32_compute((const uint8_t *)"The quick brown fox jumps "
        "over the lazy dog", 43), 0x414FA339u);
}

Test(read_file, reads_a_whole_file)
{
    byte_buffer_t content;

    cr_assert_eq(read_file("tests/fixtures/epitech/lyr/"
        "test_files_students-1-nw.lyr", 1 << 20, &content), 0);
    cr_assert_eq(content.size, 373);
    buffer_free(&content);
}

Test(read_file, reports_errno_values)
{
    byte_buffer_t content;

    cr_assert_eq(read_file("tests/no_such_file", 1 << 20, &content), ENOENT);
    cr_assert_null(content.data);
    cr_assert_eq(read_file("tests", 1 << 20, &content), EISDIR);
    cr_assert_eq(read_file("tests/fixtures/epitech/lyr/"
        "test_files_students-1-nw.lyr", 100, &content), EFBIG);
    cr_assert_null(content.data);
}

Test(read_file, reads_an_empty_file)
{
    byte_buffer_t content;

    cr_assert_eq(read_file("/dev/null", 100, &content), 0);
    cr_assert_eq(content.size, 0);
    buffer_free(&content);
}

Test(write_all, writes_every_byte)
{
    int fds[2];
    uint8_t back[5] = {0};

    cr_assert_eq(pipe(fds), 0);
    cr_assert(write_all(fds[1], (const uint8_t *)"hello", 5));
    close(fds[1]);
    cr_assert_eq(read(fds[0], back, 5), 5);
    cr_assert_eq(memcmp(back, "hello", 5), 0);
    close(fds[0]);
    cr_assert_not(write_all(-1, (const uint8_t *)"x", 1));
}
