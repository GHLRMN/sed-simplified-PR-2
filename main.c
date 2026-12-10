#include "operations.h"

#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char read_command(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "Запуск: sed_simplified ФАЙЛ -r ШАБЛОН ЗАМЕНА\n");
        fprintf(stderr, "    или sed_simplified ФАЙЛ [-d|-p|-s] ТЕКСТ\n");
        return '\0';
    }

    const char *option = argv[2];
    int expected_argc;
    if (strcmp(option, "-r") == 0) {
        expected_argc = 5;
    } else if (strcmp(option, "-d") == 0 || strcmp(option, "-p") == 0 ||
               strcmp(option, "-s") == 0) {
        expected_argc = 4;
    } else {
        fprintf(stderr, "Неизвестная команда %s\n", option);
        return '\0';
    }

    if (argc != expected_argc) {
        fprintf(stderr, "Неверное число аргументов для %s\n", option);
        return '\0';
    }

    char command = option[1];
    if ((command == 'r' || command == 'd') && argv[3][0] == '\0') {
        fprintf(stderr, "Пустой шаблон поиска для %s\n", option);
        return '\0';
    }
    return command;
}

static int process_file(FILE *input, FILE *output, char command,
                        const char *text, const char *replacement)
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    int result = 0;

    while ((length = getline(&line, &capacity, input)) != -1) {
        int has_newline = line[length - 1] == '\n';
        if (has_newline) {
            line[length - 1] = '\0';
        }
        if (write_line(output, line, has_newline, command, text, replacement) != 0) {
            perror("Не удалось записать временный файл");
            result = 1;
            break;
        }
    }

    if (result == 0 && (ferror(input) || !feof(input))) {
        perror("Не удалось прочитать входной файл");
        result = 1;
    }
    free(line);
    return result;
}

static char *make_temporary_path(const char *path)
{
    const char name_template[] = ".sed-XXXXXX";
    const char *last_slash = strrchr(path, '/');
    size_t directory_length = 0;
    if (last_slash != NULL) {
        directory_length = (size_t)(last_slash - path) + 1;
    }

    char *temporary_path = malloc(directory_length + sizeof name_template);
    if (temporary_path != NULL) {
        memcpy(temporary_path, path, directory_length);
        strcpy(temporary_path + directory_length, name_template);
    }
    return temporary_path;
}

static int edit_file(const char *path, char command,
                     const char *text, const char *replacement)
{
    FILE *input = fopen(path, "rb");
    if (input == NULL) {
        perror("Не удалось открыть входной файл");
        return 1;
    }

    char *temporary_path = make_temporary_path(path);
    if (temporary_path == NULL) {
        perror("Не удалось выделить память для имени временного файла");
        fclose(input);
        return 1;
    }

    int descriptor = mkstemp(temporary_path);
    if (descriptor == -1) {
        perror("Не удалось создать временный файл");
        free(temporary_path);
        fclose(input);
        return 1;
    }

    int result = 1;
    FILE *output = fdopen(descriptor, "wb");
    if (output == NULL) {
        perror("Не удалось открыть временный файл для записи");
        close(descriptor);
        fclose(input);
    } else {
        result = process_file(input, output, command, text, replacement);
        if (fclose(input) == EOF) {
            perror("Не удалось закрыть входной файл");
            result = 1;
        }
        if (fclose(output) == EOF) {
            perror("Не удалось записать временный файл при закрытии");
            result = 1;
        }
    }

    if (result == 0 && rename(temporary_path, path) != 0) {
        perror("Не удалось заменить входной файл");
        result = 1;
    }
    if (result != 0 && remove(temporary_path) != 0) {
        perror("Не удалось удалить временный файл");
    }
    free(temporary_path);
    return result;
}

int main(int argc, char **argv)
{
    char command = read_command(argc, argv);
    if (command == '\0') {
        return 1;
    }

    const char *replacement = NULL;
    if (command == 'r') {
        replacement = argv[4];
    }
    return edit_file(argv[1], command, argv[3], replacement);
}
