/*
** EPITECH PROJECT, 2023
** antman
** File description:
** CRC-32 (IEEE 802.3, the one of gzip and PNG)
*/

#include <stdbool.h>
#include "crc32.h"

#define CRC32_POLYNOMIAL 0xEDB88320u

static uint32_t table_entry(uint32_t index)
{
    uint32_t value = index;

    for (int bit = 0; bit < 8; bit++)
        value = (value & 1u) ? (value >> 1) ^ CRC32_POLYNOMIAL : value >> 1;
    return value;
}

uint32_t crc32_compute(const uint8_t *data, size_t size)
{
    static uint32_t table[256];
    static bool ready = false;
    uint32_t crc = 0xFFFFFFFFu;

    if (!ready) {
        for (uint32_t i = 0; i < 256; i++)
            table[i] = table_entry(i);
        ready = true;
    }
    for (size_t i = 0; i < size; i++)
        crc = table[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}
