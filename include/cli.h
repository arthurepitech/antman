/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Command line shared by antman and giantman: "program file type"
*/

#ifndef CLI_H_
    #define CLI_H_

    #include <stddef.h>
    #include <stdint.h>
    #include "byte_buffer.h"
    #include "codec.h"

    #define EXIT_ERROR 84

typedef codec_status_t (*cli_transform_t)(const uint8_t *data, size_t size,
    file_type_t type, byte_buffer_t *out, codec_info_t *info);

typedef struct cli_program_s {
    const char *name;
    const char *usage;
    size_t max_input;
    cli_transform_t transform;
} cli_program_t;

typedef enum cli_action_e {
    CLI_RUN,
    CLI_HELP,
    CLI_ERROR
} cli_action_t;

typedef struct cli_request_s {
    const char *path;
    file_type_t type;
} cli_request_t;

cli_action_t cli_parse(const cli_program_t *program, int argc,
    char *const *argv, cli_request_t *request);
int cli_main(const cli_program_t *program, int argc, char *const *argv);

#endif /* !CLI_H_ */
