/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Command line shared by antman and giantman. The result goes to the
** standard output only once it is complete: on error, nothing is written
** there, the reason goes to the error output and the exit code is 84.
*/

#include <unistd.h>
#include "bytes.h"
#include "cli.h"
#include "file_io.h"
#include "output.h"

static bool is_help(const char *argument)
{
    return text_equal(argument, "-h") || text_equal(argument, "--help");
}

static file_type_t parse_type(const char *argument)
{
    if (argument[0] >= '1' && argument[0] <= '3' && argument[1] == '\0')
        return (file_type_t)(argument[0] - '0');
    return FILE_TYPE_ANY;
}

/* "program: path: reason" on the error output, path left out when NULL. */
static void report(const cli_program_t *program, const char *path,
    const char *reason)
{
    put_text(STDERR_FILENO, program->name);
    put_text(STDERR_FILENO, ": ");
    if (path != NULL) {
        put_text(STDERR_FILENO, path);
        put_text(STDERR_FILENO, ": ");
    }
    put_text(STDERR_FILENO, reason);
    put_text(STDERR_FILENO, "\n");
}

cli_action_t cli_parse(const cli_program_t *program, int argc,
    char *const *argv, cli_request_t *request)
{
    if (argc == 2 && is_help(argv[1]))
        return CLI_HELP;
    if (argc != 3) {
        put_text(STDERR_FILENO, program->name);
        put_text(STDERR_FILENO, ": expected a file and a type, see ");
        put_text(STDERR_FILENO, program->name);
        put_text(STDERR_FILENO, " -h\n");
        return CLI_ERROR;
    }
    request->path = argv[1];
    request->type = parse_type(argv[2]);
    if (request->type == FILE_TYPE_ANY) {
        put_text(STDERR_FILENO, program->name);
        put_text(STDERR_FILENO, ": invalid type '");
        put_text(STDERR_FILENO, argv[2]);
        put_text(STDERR_FILENO, "': use 1 (text), 2 (HTML) or 3 (PPM image)\n");
        return CLI_ERROR;
    }
    return CLI_RUN;
}

static void report_wrong_type(const cli_program_t *program,
    const cli_request_t *request, const codec_info_t *info)
{
    put_text(STDERR_FILENO, program->name);
    put_text(STDERR_FILENO, ": ");
    put_text(STDERR_FILENO, request->path);
    put_text(STDERR_FILENO, ": compressed as type ");
    put_number(STDERR_FILENO, (size_t)info->type);
    put_text(STDERR_FILENO, " (");
    put_text(STDERR_FILENO, file_type_name(info->type));
    put_text(STDERR_FILENO, "), not ");
    put_number(STDERR_FILENO, (size_t)request->type);
    put_text(STDERR_FILENO, " (");
    put_text(STDERR_FILENO, file_type_name(request->type));
    put_text(STDERR_FILENO, ")\n");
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
    if (status == CODEC_WRONG_TYPE) {
        report_wrong_type(program, request, &info);
        return EXIT_ERROR;
    }
    if (status != CODEC_OK) {
        report(program, request->path, codec_status_message(status));
        return EXIT_ERROR;
    }
    if (!write_all(STDOUT_FILENO, output.data, output.size)) {
        report(program, NULL, "cannot write the output");
        exit_code = EXIT_ERROR;
    }
    buffer_free(&output);
    return exit_code;
}

static void report_read_error(const cli_program_t *program,
    const char *path, read_status_t status)
{
    if (status != READ_TOO_LARGE) {
        report(program, path, read_status_message(status));
        return;
    }
    put_text(STDERR_FILENO, program->name);
    put_text(STDERR_FILENO, ": ");
    put_text(STDERR_FILENO, path);
    put_text(STDERR_FILENO, ": file too large (the limit is ");
    put_number(STDERR_FILENO, program->max_input >> 20);
    put_text(STDERR_FILENO, " MiB)\n");
}

int cli_main(const cli_program_t *program, int argc, char *const *argv)
{
    cli_request_t request = {NULL, FILE_TYPE_ANY};
    byte_buffer_t input;
    read_status_t status = READ_OK;
    int exit_code = 0;

    switch (cli_parse(program, argc, argv, &request)) {
    case CLI_HELP:
        put_text(STDOUT_FILENO, program->usage);
        return 0;
    case CLI_ERROR:
        return EXIT_ERROR;
    case CLI_RUN:
        break;
    }
    status = read_file(request.path, program->max_input, &input);
    if (status != READ_OK) {
        report_read_error(program, request.path, status);
        return EXIT_ERROR;
    }
    exit_code = run(program, &request, &input);
    buffer_free(&input);
    return exit_code;
}
