#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <ctype.h>
#include <string.h>
#include "io.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define INPUT_LINE_MAX 63
#define INPUT_BUFFER_SIZE (INPUT_LINE_MAX + 2)

static int screen_clear_enabled;

void io_init(void)
{
#ifdef _WIN32
    HANDLE output;
    DWORD mode;

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    output = GetStdHandle(STD_OUTPUT_HANDLE);
    screen_clear_enabled = GetConsoleMode(output, &mode) &&
        SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#else
    const char *term;

    term = getenv("TERM");
    screen_clear_enabled = isatty(STDOUT_FILENO) &&
                           term != NULL && strcmp(term, "dumb") != 0;
#endif
}

void io_clear_screen(void)
{
    if (screen_clear_enabled)
        fputs("\x1b[2J\x1b[H", stdout);
}

void io_print_separator(void)
{
    puts("----------------------------------------");
}

/* read_line: принять до 63 байтов перед '\n', длинную строку дочитать */
static Status read_line(char buf[INPUT_BUFFER_SIZE])
{
    int length;
    int too_long;

    too_long = 0;
    for (;;) {
        memset(buf, 1, INPUT_BUFFER_SIZE);
        if (fgets(buf, INPUT_BUFFER_SIZE, stdin) == NULL) {
            if (ferror(stdin))
                return STATUS_IO;
            return too_long ? STATUS_FORMAT : STATUS_EOF;
        }

        length = INPUT_BUFFER_SIZE - 1;
        while (buf[length] != '\0')
            length--;
        if (length > 0 && buf[length - 1] == '\n') {
            buf[--length] = '\0';
            break;
        }
        if (length <= INPUT_LINE_MAX)
            break;
        too_long = 1;
    }
    if (too_long || memchr(buf, '\0', (unsigned int)length) != NULL)
        return STATUS_FORMAT;
    return STATUS_OK;
}

Status io_read_int(const char *prompt, int *out)
{
    char buf[INPUT_BUFFER_SIZE], *end;
    long value;
    Status status;

    if (prompt == NULL || out == NULL)
        return STATUS_FORMAT;
    printf("%s", prompt);
    fflush(stdout);
    status = read_line(buf);
    if (status != STATUS_OK)
        return status;

    errno = 0;
    value = strtol(buf, &end, 10);
    if (end == buf)
        return STATUS_FORMAT;
    if (errno == ERANGE || value < INT_MIN || value > INT_MAX)
        return STATUS_RANGE;
    while (isspace((unsigned char)*end))
        end++;
    if (*end != '\0')
        return STATUS_FORMAT;
    *out = (int)value;
    return STATUS_OK;
}

Status io_read_int_range(const char *prompt, int *out, int lo, int hi)
{
    int value;
    Status status;

    if (prompt == NULL || out == NULL || lo > hi)
        return STATUS_FORMAT;
    for (;;) {
        status = io_read_int(prompt, &value);
        if (status == STATUS_EOF || status == STATUS_IO)
            return status;
        if (status == STATUS_OK && value >= lo && value <= hi) {
            *out = value;
            return STATUS_OK;
        }
        printf("Введите целое число от %d до %d.\n", lo, hi);
    }
}

Status io_wait_enter(void)
{
    char buf[INPUT_BUFFER_SIZE];
    Status status;

    printf("\nНажмите Enter, чтобы продолжить...");
    fflush(stdout);
    do {
        status = read_line(buf);
    } while (status == STATUS_FORMAT);
    return status;
}
