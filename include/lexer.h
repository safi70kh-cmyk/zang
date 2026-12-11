#ifndef ZANG_LEXER_H
#define ZANG_LEXER_H

#include <stddef.h>

#define ZANG_MAX_TOKENS 2048
#define ZANG_MAX_LEXEME 1024

typedef enum {
    TOKEN_EOF,
    TOKEN_IDENTIFIER,
    TOKEN_STRING,
    TOKEN_NUMBER,

    TOKEN_KEEP,
    TOKEN_GKEEP,
    TOKEN_IKEEP,
    TOKEN_BKEEP,

    TOKEN_SAY,
    TOKEN_TRUE,
    TOKEN_FALSE,
    TOKEN_NULL,

    TOKEN_FUNC,
    TOKEN_RETURN,
    TOKEN_IF,
    TOKEN_ELSE,

    TOKEN_EQUAL,
    TOKEN_EQUAL_EQUAL,
    TOKEN_BANG,
    TOKEN_BANG_EQUAL,
    TOKEN_GREATER,
    TOKEN_GREATER_EQUAL,
    TOKEN_LESS,
    TOKEN_LESS_EQUAL,

    TOKEN_AND,
    TOKEN_OR,

    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_STAR,
    TOKEN_SLASH,
    TOKEN_PERCENT,

    TOKEN_LEFT_PAREN,
    TOKEN_RIGHT_PAREN,
    TOKEN_LEFT_BRACE,
    TOKEN_RIGHT_BRACE,
    TOKEN_SEMICOLON,
    TOKEN_COMMA,
    TOKEN_COLON,

    TOKEN_BLOCK_END,
    TOKEN_ERROR

} TokenType;

typedef struct {
    TokenType type;
    char lexeme[ZANG_MAX_LEXEME];
    size_t line;
} Token;

typedef struct {
    Token tokens[ZANG_MAX_TOKENS];
    size_t count;
    int had_error;
} TokenList;

void lexer_scan(const char *source, TokenList *list);
const char *token_type_name(TokenType type);

#endif
