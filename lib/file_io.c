/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Reading a whole file. Without errno, the reason of a failure comes from
** the step that failed: stat finds the file and tells a directory apart,
** open then fails only when the file cannot be read.
*/

#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include "file_io.h"

#define READ_CHUNK 65536

/*
** Reads until the end of the file rather than trusting st_size: the size of
** a pipe or of a file that grows while it is read is not known in advance.
*/
static read_status_t read_stream(int fd, size_t max_size,
    byte_buffer_t *content)
{
    ssize_t count = 0;

    while (1) {
        if (!buffer_reserve(content, READ_CHUNK))
            return READ_NO_MEMORY;
        count = read(fd, content->data + content->size, READ_CHUNK);
        if (count < 0)
            return READ_FAILED;
        if (count == 0)
            return READ_OK;
        content->size += (size_t)count;
        if (content->size > max_size)
            return READ_TOO_LARGE;
    }
}

static read_status_t check_path(const char *path, size_t max_size)
{
    struct stat info;

    if (stat(path, &info) < 0)
        return READ_NOT_FOUND;
    if (S_ISDIR(info.st_mode))
        return READ_IS_DIRECTORY;
    if (S_ISREG(info.st_mode) && (uintmax_t)info.st_size > max_size)
        return READ_TOO_LARGE;
    return READ_OK;
}

read_status_t read_file(const char *path, size_t max_size,
    byte_buffer_t *content)
{
    read_status_t status = check_path(path, max_size);
    int fd = -1;

    buffer_init(content);
    if (status != READ_OK)
        return status;
    fd = open(path, O_RDONLY);
    if (fd < 0)
        return READ_NO_PERMISSION;
    status = read_stream(fd, max_size, content);
    close(fd);
    if (status != READ_OK)
        buffer_free(content);
    return status;
}

const char *read_status_message(read_status_t status)
{
    switch (status) {
    case READ_OK:
        return "success";
    case READ_NOT_FOUND:
        return "No such file or directory";
    case READ_IS_DIRECTORY:
        return "Is a directory";
    case READ_NO_PERMISSION:
        return "Permission denied";
    case READ_TOO_LARGE:
        return "file too large";
    case READ_NO_MEMORY:
        return "not enough memory";
    case READ_FAILED:
        return "cannot read the file";
    }
    return "cannot read the file";
}
