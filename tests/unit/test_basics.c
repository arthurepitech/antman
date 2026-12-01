/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Unit tests of the byte buffer, the helpers, the CRC-32 and the file
** reader and writer
*/

#include <fcntl.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>
#include "bytes.h"
#include "crc32.h"
#include "file_io.h"
#include "helpers.h"
#include "output.h"

#define LOCKED_FILE "unit_tests_locked.tmp"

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

    cr_assert_eq(read_file("tests/fixtures/samples/song.txt", 1 << 20,
        &content), READ_OK);
    cr_assert_eq(content.size, 1118);
    buffer_free(&content);
}

Test(read_file, tells_each_failure_apart)
{
    byte_buffer_t content;

    cr_assert_eq(read_file("tests/no_such_file", 1 << 20, &content),
        READ_NOT_FOUND);
    cr_assert_null(content.data);
    cr_assert_eq(read_file("tests", 1 << 20, &content), READ_IS_DIRECTORY);
    cr_assert_eq(read_file("tests/fixtures/samples/song.txt", 100, &content),
        READ_TOO_LARGE);
    cr_assert_null(content.data);
}

/* The subject: the programs must work on files they may only read. */
Test(read_file, reads_a_read_only_file_and_refuses_an_unreadable_one)
{
    byte_buffer_t content;
    int fd = open(LOCKED_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);

    cr_assert_geq(fd, 0);
    cr_assert_eq(write(fd, "abc", 3), 3);
    close(fd);
    chmod(LOCKED_FILE, 0444);
    cr_assert_eq(read_file(LOCKED_FILE, 100, &content), READ_OK);
    cr_assert_eq(content.size, 3);
    buffer_free(&content);
    chmod(LOCKED_FILE, 0);
    if (geteuid() != 0)
        cr_assert_eq(read_file(LOCKED_FILE, 100, &content),
            READ_NO_PERMISSION);
    unlink(LOCKED_FILE);
}

Test(read_status_message, describes_every_status)
{
    cr_assert_str_eq(read_status_message(READ_NOT_FOUND),
        "No such file or directory");
    cr_assert_str_eq(read_status_message(READ_IS_DIRECTORY),
        "Is a directory");
    cr_assert_str_eq(read_status_message(READ_NO_PERMISSION),
        "Permission denied");
    for (int status = READ_OK; status <= READ_FAILED; status++)
        cr_assert_gt(text_length(read_status_message(
            (read_status_t)status)), 0);
}

Test(read_file, reads_an_empty_file)
{
    byte_buffer_t content;

    cr_assert_eq(read_file("/dev/null", 100, &content), READ_OK);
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

Test(put_number, writes_decimal_digits)
{
    int fds[2];
    char back[32] = {0};

    cr_assert_eq(pipe(fds), 0);
    cr_assert(put_number(fds[1], 0));
    cr_assert(put_text(fds[1], " "));
    cr_assert(put_number(fds[1], 18446744073709551615ULL));
    close(fds[1]);
    cr_assert_eq(read(fds[0], back, sizeof(back) - 1), 22);
    cr_assert_str_eq(back, "0 18446744073709551615");
    close(fds[0]);
}

Test(bytes, copy_move_compare_and_find)
{
    uint8_t data[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    uint8_t copy[8] = {0};

    bytes_copy(copy, data, 8);
    cr_assert(bytes_equal(copy, data, 8));
    bytes_move(data + 2, data, 5);
    cr_assert(bytes_equal(data, (const uint8_t []){1, 2, 1, 2, 3, 4, 5, 8},
        8));
    bytes_move(data, data + 3, 5);
    cr_assert(bytes_equal(data, (const uint8_t []){2, 3, 4, 5, 8, 4, 5, 8},
        8));
    cr_assert_not(bytes_equal(data, copy, 8));
    cr_assert(bytes_equal(data, copy, 0));
    cr_assert_eq(bytes_find(copy, 5, 8), copy + 4);
    cr_assert_null(bytes_find(copy, 9, 8));
    cr_assert_null(bytes_find(copy, 5, 4));
}

Test(bytes, allocates_zeroed_arrays)
{
    uint16_t *small = alloc_u16_zeroed(1000);
    uint32_t *large = alloc_u32_zeroed(1000);

    cr_assert_not_null(small);
    cr_assert_not_null(large);
    for (int i = 0; i < 1000; i++)
        cr_assert(small[i] == 0 && large[i] == 0);
    free(small);
    free(large);
    cr_assert_null(alloc_u32_zeroed(SIZE_MAX / 2));
    cr_assert_null(alloc_u16_zeroed(SIZE_MAX / 2 + 1));
}

Test(bytes, measures_and_compares_text)
{
    cr_assert_eq(text_length(""), 0);
    cr_assert_eq(text_length("antman"), 6);
    cr_assert(text_equal("-h", "-h"));
    cr_assert_not(text_equal("-h", "-hx"));
    cr_assert_not(text_equal("--help", "--hel"));
    cr_assert(text_equal("", ""));
}
