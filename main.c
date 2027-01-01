#include "lexer.h"

#include <stdio.h>
#include <stdlib.h>

static char *read_stream(FILE *stream, size_t *length)
{
    size_t capacity = 4096;
    size_t used = 0;
    char *buffer = malloc(capacity);

    if (buffer == NULL)
        return NULL;

    for (;;) {
        if (used + 2048 + 1 > capacity) {
            capacity *= 2;
            char *larger = realloc(buffer, capacity);
            if (larger == NULL) {
                free(buffer);
                return NULL;
            }
            buffer = larger;
        }

        size_t n = fread(buffer + used, 1, capacity - used - 1, stream);
        used += n;

        if (n == 0) {
            if (ferror(stream)) {
                free(buffer);
                return NULL;
            }
            break;
        }
    }

    buffer[used] = '\0';
    *length = used;
    return buffer;
}

int main(int argc, char *argv[])
{
    FILE *input = stdin;
    size_t length = 0;
    char *source;

    if (argc > 2) {
        fprintf(stderr, "Usage: %s [source_file.c]\n", argv[0]);
        return 1;
    }

    if (argc == 2) {
        input = fopen(argv[1], "rb");
        if (input == NULL) {
            perror("Could not open input file");
            return 1;
        }
    } else {
        printf("Enter C code (press Ctrl+D when finished):\n");
    }

    source = read_stream(input, &length);
    if (input != stdin)
        fclose(input);

    if (source == NULL) {
        fprintf(stderr, "Error: could not read input.\n");
        return 1;
    }

    Lexer lexer;
    lexer_init(&lexer, source, length);

    printf("\n%-6s %-6s %-16s %s\n", "LINE", "COL", "TOKEN TYPE", "LEXEME");
    printf("----------------------------------------------------\n");

    for (;;) {
        Token token = lexer_next_token(&lexer);
        if (token.type == TOK_EOF)
            break;

        printf("%-6d %-6d %-16s %s\n",
               token.line, token.column,
               token_type_name(token.type), token.lexeme);
    }

    free(source);
    return 0;
}
