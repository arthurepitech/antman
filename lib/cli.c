/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Command line shared by antman and giantman. The result goes to the
** standard output only once it is complete: on error, nothing is written
** there, the reason goes to the error output and the exit code is 84.
*/

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "cli.h"
#include "file_io.h"

static bool is_help(const char *argument)
{
    return strcmp(argument, "-h") == 0 || strcmp(argument, "--help") == 0;
}

static file_type_t parse_type(const char *argument)
{
    if (argument[0] >= '1' && argument[0] <= '3' && argument[1] == '\0')
        return (file_type_t)(argument[0] - '0');
    return FILE_TYPE_ANY;
}

cli_action_t cli_parse(const cli_program_t *program, int argc,
    char *const *argv, cli_request_t *request)
{
    if (argc == 2 && is_help(argv[1]))
        return CLI_HELP;
    if (argc != 3) {
        fprintf(stderr, "%s: expected a file and a type, see %s -h\n",
            program->name, program->name);
        return CLI_ERROR;
    }
    request->path = argv[1];
    request->type = parse_type(argv[2]);
    if (request->type == FILE_TYPE_ANY) {
        fprintf(stderr, "%s: invalid type '%s': use 1 (text), 2 (HTML) or 3 "
            "(PPM image)\n", program->name, argv[2]);
        return CLI_ERROR;
    }
    return CLI_RUN;
}

static void report_codec_error(const cli_program_t *program,
    const cli_request_t *request, codec_status_t status,
    const codec_info_t *info)
{
    if (status == CODEC_WRONG_TYPE) {
        fprintf(stderr, "%s: %s: compressed as type %d (%s), not %d (%s)\n",
            program->name, request->path, (int)info->type,
            file_type_name(info->type), (int)request->type,
            file_type_name(request->type));
        return;
    }
    fprintf(stderr, "%s: %s: %s\n", program->name, request->path,
        codec_status_message(status));
}

static int run(const cli_program_t *program, const cli_request_t *request,
    const byte_buffer_t *input)
{
    byte_buffer_t output;
    codec_info_t info;
    codec_status_t status = CODEC_OK;
    int exit_code = 0;

    buffer_init(&output);
    status = program->transform(input->data, input->size, request->type,
        &output, &info);
    if (status != CODEC_OK) {
        report_codec_error(program, request, status, &info);
        return EXIT_ERROR;
    }
    if (!write_all(STDOUT_FILENO, output.data, output.size)) {
        fprintf(stderr, "%s: cannot write the output: %s\n", program->name,
            strerror(errno));
        exit_code = EXIT_ERROR;
    }
    buffer_free(&output);
    return exit_code;
}

int cli_main(const cli_program_t *program, int argc, char *const *argv)
{
    cli_request_t request = {NULL, FILE_TYPE_ANY};
    byte_buffer_t input;
    int error = 0;
    int exit_code = 0;

    switch (cli_parse(program, argc, argv, &request)) {
    case CLI_HELP:
        fputs(program->usage, stdout);
        return 0;
    case CLI_ERROR:
        return EXIT_ERROR;
    case CLI_RUN:
        break;
    }
    error = read_file(request.path, program->max_input, &input);
    if (error == EFBIG) {
        fprintf(stderr, "%s: %s: file too large (the limit is %zu MiB)\n",
            program->name, request.path, program->max_input >> 20);
        return EXIT_ERROR;
    }
    if (error != 0) {
        fprintf(stderr, "%s: %s: %s\n", program->name, request.path,
            strerror(error));
        return EXIT_ERROR;
    }
    exit_code = run(program, &request, &input);
    buffer_free(&input);
    return exit_code;
}
