#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>

#include "parser.h"
#include "variables.h"

#define ZANG_VERSION "0.3.0-dev"
#define INPUT_SIZE 4096

#define RESET   "\033[0m"
#define GREEN   "\033[1;32m"
#define PURPLE  "\033[1;35m"
#define YELLOW  "\033[1;33m"
#define CYAN    "\033[1;36m"
#define GRAY    "\033[90m"
#define MAGENTA "\033[1;35m"

static int colors_enabled = 0;

static int is_keyword(const char *word) {
    const char *keywords[] = {
        "keep", "gKeep", "iKeep", "bKeep",
        "say", "if", "else", "return", "?func",
        NULL
    };

    for (int i = 0; keywords[i] != NULL; i++) {
        if (strcmp(word, keywords[i]) == 0) return 1;
    }

    return 0;
}

static int is_boolean(const char *word) {
    return strcmp(word, "True") == 0 ||
           strcmp(word, "False") == 0 ||
           strcmp(word, "Null") == 0;
}

static void colored(const char *color, const char *text) {
    if (colors_enabled) printf("%s%s%s", color, text, RESET);
    else printf("%s", text);
}

static void print_prompt(void) {
    colored(GREEN, "?>>> ");
}

static void highlight_code(const char *code) {
    size_t i = 0;

    while (code[i] != '\0') {
        char c = code[i];

        if (c == '"') {
            size_t start = i++;

            while (code[i] != '\0') {
                if (code[i] == '\\' && code[i + 1] != '\0') {
                    i += 2;
                    continue;
                }

                if (code[i++] == '"') break;
            }

            char part[INPUT_SIZE];
            size_t len = i - start;

            if (len >= sizeof(part)) len = sizeof(part) - 1;

            memcpy(part, code + start, len);
            part[len] = '\0';

            colored(GREEN, part);
            continue;
        }

        if (c == '/' && code[i + 1] == '#') {
            colored(GRAY, code + i);
            break;
        }

        if (strncmp(code + i, "?func", 5) == 0 &&
            !(isalnum((unsigned char)code[i + 5]) ||
              code[i + 5] == '_')) {
            colored(PURPLE, "?func");
            i += 5;
            continue;
        }

        if (isalpha((unsigned char)c) || c == '_') {
            char word[128];
            size_t len = 0;

            while ((isalnum((unsigned char)code[i]) ||
                    code[i] == '_') &&
                   len < sizeof(word) - 1) {
                word[len++] = code[i++];
            }

            word[len] = '\0';

            if (is_boolean(word)) colored(CYAN, word);
            else if (is_keyword(word)) colored(PURPLE, word);
            else printf("%s", word);

            continue;
        }

        if (isdigit((unsigned char)c)) {
            char number[128];
            size_t len = 0;

            while ((isdigit((unsigned char)code[i]) ||
                    code[i] == '.') &&
                   len < sizeof(number) - 1) {
                number[len++] = code[i++];
            }

            number[len] = '\0';
            colored(YELLOW, number);
            continue;
        }

        if (strchr("=+-*/!<>", c) != NULL) {
            char op[3] = {c, '\0', '\0'};

            if ((c == '=' || c == '!' || c == '<' || c == '>') &&
                code[i + 1] == '=') {
                op[1] = '=';
                i += 2;
            } else {
                i++;
            }

            colored(MAGENTA, op);
            continue;
        }

        putchar(c);
        i++;
    }
}

static int has_zng_extension(const char *filename) {
    size_t length = strlen(filename);

    return length >= 4 &&
           strcmp(filename + length - 4, ".zng") == 0;
}

static int run_file(const char *filename, ZEnvironment *environment) {
    if (!has_zng_extension(filename)) {
        fprintf(stderr, "Zang error: Source files must use the .zng extension.\n");
        return 1;
    }

    FILE *file = fopen(filename, "rb");

    if (file == NULL) {
        perror("Zang: Could not open file");
        return 1;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fprintf(stderr, "Zang error: Could not read file.\n");
        fclose(file);
        return 1;
    }

    long length = ftell(file);

    if (length < 0) {
        fprintf(stderr, "Zang error: Could not determine file size.\n");
        fclose(file);
        return 1;
    }

    rewind(file);

    char *source = malloc((size_t)length + 1);

    if (source == NULL) {
        fprintf(stderr, "Zang error: Not enough memory.\n");
        fclose(file);
        return 1;
    }

    size_t bytes_read = fread(source, 1, (size_t)length, file);

    if (bytes_read != (size_t)length || ferror(file)) {
        fprintf(stderr, "Zang error: Could not read complete file.\n");
        free(source);
        fclose(file);
        return 1;
    }

    source[bytes_read] = '\0';
    fclose(file);

    int success = parser_execute(source, environment);

    free(source);

    return success ? 0 : 1;
}

static int run_repl(ZEnvironment *environment) {
    char input[INPUT_SIZE];

    printf("\nZang %s\n", ZANG_VERSION);
    printf("Interactive Shell\n");
    printf("Type 'help' for help or 'exit' to quit.\n\n");

    while (1) {
        print_prompt();
        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("\nGoodbye!\n");
            break;
        }

        input[strcspn(input, "\n")] = '\0';

        if (colors_enabled) {
            printf("\r\033[2K");
            print_prompt();
            highlight_code(input);
            putchar('\n');
        }

        if (strcmp(input, "exit") == 0) {
            printf("\nGoodbye!\n");
            break;
        }

        if (strcmp(input, "help") == 0) {
            printf("Zang Interactive Shell\n");
            printf("Supported: declarations, assignments, say()\n");
            printf("Commands: help, exit\n");
            continue;
        }

        if (input[0] == '\0') continue;

        parser_execute(input, environment);
    }

    return 0;
}

int main(int argc, char *argv[]) {
    ZEnvironment environment;

    colors_enabled = isatty(STDOUT_FILENO);

    zenv_init(&environment);

    if (argc > 2) {
        fprintf(stderr, "Usage: zang [file.zng]\n");
        return 1;
    }

    if (argc == 2) {
        return run_file(argv[1], &environment);
    }

    return run_repl(&environment);
}
