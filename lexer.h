#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>

#define MAX_LEXEME 256

typedef enum {
    TOK_KEYWORD,
    TOK_IDENTIFIER,
    TOK_INTEGER,
    TOK_FLOAT,
    TOK_STRING,
    TOK_CHARACTER,
    TOK_OPERATOR,
    TOK_SEPARATOR,
    TOK_PREPROCESSOR,
    TOK_UNKNOWN,
    TOK_EOF
} TokenType;

typedef struct {
    TokenType type;
    char lexeme[MAX_LEXEME];
    int line;
    int column;
} Token;

typedef struct {
    const char *source;
    size_t length;
    size_t position;
    int line;
    int column;
} Lexer;

void lexer_init(Lexer *lexer, const char *source, size_t length);
Token lexer_next_token(Lexer *lexer);
const char *token_type_name(TokenType type);

#endif
