/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Reading a whole file, writing a whole buffer
*/

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include "file_io.h"

#define READ_CHUNK 65536

/*
** Reads until the end of the file rather than trusting st_size: the size of
** a pipe or of a file that grows while it is read is not known in advance.
*/
static int read_stream(int fd, size_t max_size, byte_buffer_t *content)
{
    ssize_t count = 0;

    while (1) {
        if (!buffer_reserve(content, READ_CHUNK))
            return ENOMEM;
        count = read(fd, content->data + content->size, READ_CHUNK);
        if (count < 0 && errno == EINTR)
            continue;
        if (count < 0)
            return errno;
        if (count == 0)
            return 0;
        content->size += (size_t)count;
        if (content->size > max_size)
            return EFBIG;
    }
}

int read_file(const char *path, size_t max_size, byte_buffer_t *content)
{
    struct stat info;
    int fd = open(path, O_RDONLY);
    int status = 0;

    buffer_init(content);
    if (fd < 0)
        return errno;
    if (fstat(fd, &info) < 0)
        status = errno;
    else if (S_ISDIR(info.st_mode))
        status = EISDIR;
    else if (S_ISREG(info.st_mode) && (uintmax_t)info.st_size > max_size)
        status = EFBIG;
    else
        status = read_stream(fd, max_size, content);
    close(fd);
    if (status != 0)
        buffer_free(content);
    return status;
}

bool write_all(int fd, const uint8_t *data, size_t size)
{
    ssize_t count = 0;

    while (size > 0) {
        count = write(fd, data, size);
        if (count < 0 && errno == EINTR)
            continue;
        if (count <= 0)
            return false;
        data += count;
        size -= (size_t)count;
    }
    return true;
}
