#include "operations.h"

#include <string.h>

static int write_replaced_line(FILE *output, const char *line,
                               const char *pattern, const char *replacement)
{
    size_t pattern_length = strlen(pattern);
    const char *start = line;
    const char *match = strstr(start, pattern);

    while (match != NULL) {
        size_t prefix_length = (size_t)(match - start);
        if (fwrite(start, 1, prefix_length, output) != prefix_length) {
            return 1;
        }
        if (fputs(replacement, output) == EOF) {
            return 1;
        }

        start = match + pattern_length;
        match = strstr(start, pattern);
    }

    if (fputs(start, output) == EOF) {
        return 1;
    }
    return 0;
}

int write_line(FILE *output, const char *line, int has_newline,
               char command, const char *text, const char *replacement)
{
    if (command == 'd' && strstr(line, text) != NULL) {
        return 0;
    }

    if (command == 'r') {
        if (write_replaced_line(output, line, text, replacement) != 0) {
            return 1;
        }
    } else {
        if (command == 'p' && fputs(text, output) == EOF) {
            return 1;
        }
        if (fputs(line, output) == EOF) {
            return 1;
        }
        if (command == 's' && fputs(text, output) == EOF) {
            return 1;
        }
    }

    if (has_newline && fputc('\n', output) == EOF) {
        return 1;
    }
    return 0;
}
