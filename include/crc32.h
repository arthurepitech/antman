/*
** EPITECH PROJECT, 2023
** antman
** File description:
** CRC-32 (IEEE 802.3, the one of gzip and PNG)
*/

#ifndef CRC32_H_
    #define CRC32_H_

    #include <stddef.h>
    #include <stdint.h>

uint32_t crc32_compute(const uint8_t *data, size_t size);

#endif /* !CRC32_H_ */
