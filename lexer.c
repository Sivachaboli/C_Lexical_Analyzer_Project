#include "lexer.h"

#include <ctype.h>
#include <string.h>

static const char *keywords[] = {
    "auto", "break", "case", "char", "const", "continue", "default",
    "do", "double", "else", "enum", "extern", "float", "for", "goto",
    "if", "inline", "int", "long", "register", "restrict", "return",
    "short", "signed", "sizeof", "static", "struct", "switch",
    "typedef", "union", "unsigned", "void", "volatile", "while",
    "_Alignas", "_Alignof", "_Atomic", "_Bool", "_Complex",
    "_Generic", "_Imaginary", "_Noreturn", "_Static_assert",
    "_Thread_local"
};

static const char *operators[] = {
    "%:%:", ">>=", "<<=", "...", "->", "++", "--", "&&", "||",
    "<=", ">=", "==", "!=", "+=", "-=", "*=", "/=", "%=",
    "&=", "|=", "^=", "<<", ">>", "##",
    "+", "-", "*", "/", "%", "=", "<", ">", "!", "&", "|",
    "^", "~", "?", ":", "."
};

static int at_end(const Lexer *lexer)
{
    return lexer->position >= lexer->length;
}

static char current(const Lexer *lexer)
{
    return at_end(lexer) ? '\0' : lexer->source[lexer->position];
}

static char peek(const Lexer *lexer, size_t offset)
{
    size_t p = lexer->position + offset;
    return p >= lexer->length ? '\0' : lexer->source[p];
}

static char advance(Lexer *lexer)
{
    char c = current(lexer);
    if (!at_end(lexer)) {
        lexer->position++;
        if (c == '\n') {
            lexer->line++;
            lexer->column = 1;
        } else {
            lexer->column++;
        }
    }
    return c;
}

static void add_char(Token *token, char c)
{
    size_t n = strlen(token->lexeme);
    if (n + 1 < sizeof(token->lexeme)) {
        token->lexeme[n] = c;
        token->lexeme[n + 1] = '\0';
    }
}

static Token make_token(Lexer *lexer, TokenType type)
{
    Token token;
    token.type = type;
    token.lexeme[0] = '\0';
    token.line = lexer->line;
    token.column = lexer->column;
    return token;
}

static int is_keyword(const char *word)
{
    size_t count = sizeof(keywords) / sizeof(keywords[0]);
    for (size_t i = 0; i < count; i++) {
        if (strcmp(word, keywords[i]) == 0)
            return 1;
    }
    return 0;
}

static void skip_spaces_and_comments(Lexer *lexer)
{
    for (;;) {
        while (isspace((unsigned char)current(lexer)))
            advance(lexer);

        if (current(lexer) == '/' && peek(lexer, 1) == '/') {
            while (!at_end(lexer) && current(lexer) != '\n')
                advance(lexer);
        } else if (current(lexer) == '/' && peek(lexer, 1) == '*') {
            advance(lexer);
            advance(lexer);
            while (!at_end(lexer)) {
                if (current(lexer) == '*' && peek(lexer, 1) == '/') {
                    advance(lexer);
                    advance(lexer);
                    break;
                }
                advance(lexer);
            }
        } else {
            break;
        }
    }
}

static Token scan_identifier(Lexer *lexer)
{
    Token token = make_token(lexer, TOK_IDENTIFIER);
    while (isalnum((unsigned char)current(lexer)) || current(lexer) == '_')
        add_char(&token, advance(lexer));

    if (is_keyword(token.lexeme))
        token.type = TOK_KEYWORD;
    return token;
}

static Token scan_number(Lexer *lexer)
{
    Token token = make_token(lexer, TOK_INTEGER);
    int is_float = 0;

    if (current(lexer) == '0' && (peek(lexer, 1) == 'x' || peek(lexer, 1) == 'X')) {
        add_char(&token, advance(lexer));
        add_char(&token, advance(lexer));
        while (isxdigit((unsigned char)current(lexer)))
            add_char(&token, advance(lexer));
    } else {
        while (isdigit((unsigned char)current(lexer)))
            add_char(&token, advance(lexer));

        if (current(lexer) == '.') {
            is_float = 1;
            add_char(&token, advance(lexer));
            while (isdigit((unsigned char)current(lexer)))
                add_char(&token, advance(lexer));
        }

        if (current(lexer) == 'e' || current(lexer) == 'E') {
            is_float = 1;
            add_char(&token, advance(lexer));
            if (current(lexer) == '+' || current(lexer) == '-')
                add_char(&token, advance(lexer));
            while (isdigit((unsigned char)current(lexer)))
                add_char(&token, advance(lexer));
        }
    }

    if (is_float) {
        if (current(lexer) == 'f' || current(lexer) == 'F' ||
            current(lexer) == 'l' || current(lexer) == 'L')
            add_char(&token, advance(lexer));
        token.type = TOK_FLOAT;
    } else {
        while (current(lexer) == 'u' || current(lexer) == 'U' ||
               current(lexer) == 'l' || current(lexer) == 'L')
            add_char(&token, advance(lexer));
    }
    return token;
}

static Token scan_quoted(Lexer *lexer, char quote, TokenType type)
{
    Token token = make_token(lexer, type);
    add_char(&token, advance(lexer)); /* opening quote */

    while (!at_end(lexer)) {
        char c = advance(lexer);
        add_char(&token, c);

        if (c == '\\' && !at_end(lexer)) {
            add_char(&token, advance(lexer)); /* escaped character */
        } else if (c == quote) {
            return token;
        } else if (c == '\n') {
            token.type = TOK_UNKNOWN;
            return token;
        }
    }

    token.type = TOK_UNKNOWN; /* unterminated string/character */
    return token;
}

static Token scan_operator_or_punctuation(Lexer *lexer)
{
    Token token = make_token(lexer, TOK_UNKNOWN);
    size_t count = sizeof(operators) / sizeof(operators[0]);

    for (size_t i = 0; i < count; i++) {
        size_t n = strlen(operators[i]);
        if (lexer->position + n <= lexer->length &&
            strncmp(lexer->source + lexer->position, operators[i], n) == 0) {
            token.type = TOK_OPERATOR;
            for (size_t j = 0; j < n; j++)
                add_char(&token, advance(lexer));
            return token;
        }
    }

    if (strchr("(){}[];,", current(lexer)) != NULL) {
        token.type = TOK_SEPARATOR;
        add_char(&token, advance(lexer));
    } else if (current(lexer) == '#') {
        token.type = TOK_PREPROCESSOR;
        add_char(&token, advance(lexer));
    } else {
        add_char(&token, advance(lexer));
    }
    return token;
}

void lexer_init(Lexer *lexer, const char *source, size_t length)
{
    lexer->source = source;
    lexer->length = length;
    lexer->position = 0;
    lexer->line = 1;
    lexer->column = 1;
}

Token lexer_next_token(Lexer *lexer)
{
    skip_spaces_and_comments(lexer);

    if (at_end(lexer))
        return make_token(lexer, TOK_EOF);

    unsigned char c = (unsigned char)current(lexer);

    if (isalpha(c) || c == '_')
        return scan_identifier(lexer);
    if (isdigit(c))
        return scan_number(lexer);
    if (current(lexer) == '"')
        return scan_quoted(lexer, '"', TOK_STRING);
    if (current(lexer) == '\'')
        return scan_quoted(lexer, '\'', TOK_CHARACTER);

    return scan_operator_or_punctuation(lexer);
}

const char *token_type_name(TokenType type)
{
    switch (type) {
        case TOK_KEYWORD: return "Keyword";
        case TOK_IDENTIFIER: return "Identifier";
        case TOK_INTEGER: return "Integer";
        case TOK_FLOAT: return "Float";
        case TOK_STRING: return "String";
        case TOK_CHARACTER: return "Character";
        case TOK_OPERATOR: return "Operator";
        case TOK_SEPARATOR: return "Separator";
        case TOK_PREPROCESSOR: return "Preprocessor";
        case TOK_UNKNOWN: return "Unknown";
        case TOK_EOF: return "EOF";
        default: return "Unknown";
    }
}
