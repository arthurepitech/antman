/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Unit tests of the command line shared by antman and giantman
*/

#include "helpers.h"
#include <criterion/redirect.h>
#include "cli.h"

#define LYRICS "tests/fixtures/epitech/lyr/test_files_students-1-nw.lyr"

static const cli_program_t PROGRAM = {"antman", "USAGE\n", 1 << 20,
    codec_compress};

static cli_action_t parse(int argc, char **argv, cli_request_t *request)
{
    return cli_parse(&PROGRAM, argc, argv, request);
}

Test(cli_parse, reads_a_file_and_a_type)
{
    char *argv[] = {"antman", "song.lyr", "1", NULL};
    char *html[] = {"antman", "page.html", "2", NULL};
    cli_request_t request;

    cr_assert_eq(parse(3, argv, &request), CLI_RUN);
    cr_assert_str_eq(request.path, "song.lyr");
    cr_assert_eq(request.type, FILE_TYPE_TEXT);
    cr_assert_eq(parse(3, html, &request), CLI_RUN);
    cr_assert_eq(request.type, FILE_TYPE_HTML);
}

Test(cli_parse, shows_help)
{
    char *short_help[] = {"antman", "-h", NULL};
    char *long_help[] = {"antman", "--help", NULL};
    cli_request_t request;

    cr_assert_eq(parse(2, short_help, &request), CLI_HELP);
    cr_assert_eq(parse(2, long_help, &request), CLI_HELP);
}

/* Regression: without arguments, the first version read argv[1] (NULL). */
Test(cli_parse, refuses_a_wrong_number_of_arguments,
    .init = cr_redirect_stderr)
{
    char *none[] = {"antman", NULL};
    char *one[] = {"antman", "file", NULL};
    char *three[] = {"antman", "file", "1", "extra", NULL};
    cli_request_t request;

    cr_assert_eq(parse(1, none, &request), CLI_ERROR);
    cr_assert_eq(parse(2, one, &request), CLI_ERROR);
    cr_assert_eq(parse(4, three, &request), CLI_ERROR);
    fflush(stderr);
    cr_assert_stderr_eq_str(
        "antman: expected a file and a type, see antman -h\n"
        "antman: expected a file and a type, see antman -h\n"
        "antman: expected a file and a type, see antman -h\n");
}

/* Regression: the first version accepted "1abc" and ignored type 9. */
Test(cli_parse, accepts_only_types_1_to_3, .init = cr_redirect_stderr)
{
    const char *types[] = {"0", "4", "12", "1abc", "", "-1", " 1"};
    char *argv[] = {"antman", "file", NULL, NULL};
    cli_request_t request;

    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
        argv[2] = (char *)types[i];
        cr_assert_eq(parse(3, argv, &request), CLI_ERROR, "'%s'", types[i]);
    }
}

Test(cli_main, prints_the_usage_on_the_standard_output,
    .init = cr_redirect_stdout)
{
    char *argv[] = {"antman", "-h", NULL};

    cr_assert_eq(cli_main(&PROGRAM, 2, argv), 0);
    fflush(stdout);
    cr_assert_stdout_eq_str("USAGE\n");
}

Test(cli_main, reports_a_missing_file, .init = cr_redirect_stderr)
{
    char *argv[] = {"antman", "tests/missing.txt", "1", NULL};

    cr_assert_eq(cli_main(&PROGRAM, 3, argv), EXIT_ERROR);
    fflush(stderr);
    cr_assert_stderr_eq_str(
        "antman: tests/missing.txt: No such file or directory\n");
}

Test(cli_main, reports_a_directory, .init = cr_redirect_stderr)
{
    char *argv[] = {"antman", "tests", "1", NULL};

    cr_assert_eq(cli_main(&PROGRAM, 3, argv), EXIT_ERROR);
    fflush(stderr);
    cr_assert_stderr_eq_str("antman: tests: Is a directory\n");
}

Test(cli_main, reports_a_file_above_the_limit, .init = cr_redirect_stderr)
{
    cli_program_t tiny = PROGRAM;
    char *argv[] = {"antman", LYRICS, "1", NULL};

    tiny.max_input = 100;
    cr_assert_eq(cli_main(&tiny, 3, argv), EXIT_ERROR);
    fflush(stderr);
    cr_assert_stderr_eq_str("antman: " LYRICS
        ": file too large (the limit is 0 MiB)\n");
}

Test(cli_main, reports_a_file_antman_did_not_write,
    .init = cr_redirect_stderr)
{
    cli_program_t giantman = {"giantman", "", 1 << 20, codec_decompress};
    char *not_ours[] = {"giantman", LYRICS, "1", NULL};

    cr_assert_eq(cli_main(&giantman, 3, not_ours), EXIT_ERROR);
    fflush(stderr);
    cr_assert_stderr_eq_str("giantman: " LYRICS
        ": not a file compressed by antman\n");
}

Test(cli_main, compresses_to_the_standard_output, .init = cr_redirect_stdout)
{
    char *argv[] = {"antman", LYRICS, "1", NULL};
    FILE *out = NULL;
    uint8_t head[4] = {0};

    cr_assert_eq(cli_main(&PROGRAM, 3, argv), 0);
    fflush(stdout);
    out = cr_get_redirected_stdout();
    cr_assert_eq(fread(head, 1, 4, out), 4);
    cr_assert_eq(memcmp(head, "ANT\x01", 4), 0);
}
