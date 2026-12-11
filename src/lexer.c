#include "lexer.h"

#include <ctype.h>
#include <string.h>

static const char *source;
static size_t current;
static size_t line_number;
static TokenList *tokens;

static char peek(void) {
    return source[current];
}

static char peek_next(void) {
    if (source[current] == '\0') return '\0';
    return source[current + 1];
}

static char advance(void) {
    char c = source[current];
    if (c != '\0') current++;
    return c;
}

static int match(char expected) {
    if (peek() != expected) return 0;
    advance();
    return 1;
}

static void add_token(TokenType type, const char *text, size_t length) {
    if (tokens->count >= ZANG_MAX_TOKENS ||
        length >= ZANG_MAX_LEXEME) {
        tokens->had_error = 1;
        return;
    }

    Token *token = &tokens->tokens[tokens->count++];
    token->type = type;
    memcpy(token->lexeme, text, length);
    token->lexeme[length] = '\0';
    token->line = line_number;
}

static void add_simple(TokenType type, const char *text) {
    add_token(type, text, strlen(text));
}

static void skip_whitespace(void) {
    while (peek() == ' ' || peek() == '\r' ||
           peek() == '\t' || peek() == '\n') {
        if (advance() == '\n') line_number++;
    }
}

static TokenType keyword_type(const char *text) {
    if (strcmp(text, "keep") == 0) return TOKEN_KEEP;
    if (strcmp(text, "gKeep") == 0) return TOKEN_GKEEP;
    if (strcmp(text, "iKeep") == 0) return TOKEN_IKEEP;
    if (strcmp(text, "bKeep") == 0) return TOKEN_BKEEP;
    if (strcmp(text, "say") == 0) return TOKEN_SAY;
    if (strcmp(text, "True") == 0) return TOKEN_TRUE;
    if (strcmp(text, "False") == 0) return TOKEN_FALSE;
    if (strcmp(text, "Null") == 0) return TOKEN_NULL;
    if (strcmp(text, "return") == 0) return TOKEN_RETURN;
    if (strcmp(text, "if") == 0) return TOKEN_IF;
    if (strcmp(text, "else") == 0) return TOKEN_ELSE;

    return TOKEN_IDENTIFIER;
}

static void scan_identifier(void) {
    size_t start = current;

    while (isalnum((unsigned char)peek()) || peek() == '_') {
        advance();
    }

    size_t length = current - start;

    if (length >= ZANG_MAX_LEXEME) {
        tokens->had_error = 1;
        return;
    }

    char text[ZANG_MAX_LEXEME];
    memcpy(text, source + start, length);
    text[length] = '\0';

    add_token(keyword_type(text), text, length);
}

static void scan_number(void) {
    size_t start = current;

    while (isdigit((unsigned char)peek())) advance();

    if (peek() == '.' && isdigit((unsigned char)peek_next())) {
        advance();
        while (isdigit((unsigned char)peek())) advance();
    }

    add_token(TOKEN_NUMBER, source + start, current - start);
}

static void scan_string(void) {
    size_t start = current;

    while (peek() != '"' && peek() != '\0') {
        if (peek() == '\\' && peek_next() != '\0') {
            advance();
            advance();
            continue;
        }

        if (advance() == '\n') line_number++;
    }

    if (peek() == '\0') {
        tokens->had_error = 1;
        add_simple(TOKEN_ERROR, "Unterminated string");
        return;
    }

    add_token(TOKEN_STRING, source + start, current - start);
    advance();
}

static void skip_comment(void) {
    advance();

    if (match('#')) {
        while (peek() != '\0') {
            if (peek() == '\\' &&
                peek_next() == '#' &&
                source[current + 2] == '#') {
                advance();
                advance();
                advance();
                return;
            }

            if (advance() == '\n') line_number++;
        }

        tokens->had_error = 1;
        return;
    }

    while (peek() != '\n' && peek() != '\0') advance();
}

static void scan_token(void) {
    skip_whitespace();

    if (peek() == '\0') return;

    if (peek() == '/' && peek_next() == '#') {
        advance();
        skip_comment();
        return;
    }

    if (peek() == '?' &&
        strncmp(source + current, "?func", 5) == 0 &&
        !(isalnum((unsigned char)source[current + 5]) ||
          source[current + 5] == '_')) {
        current += 5;
        add_simple(TOKEN_FUNC, "?func");
        return;
    }

    char c = advance();

    if (isalpha((unsigned char)c) || c == '_') {
        current--;
        scan_identifier();
        return;
    }

    if (isdigit((unsigned char)c)) {
        current--;
        scan_number();
        return;
    }

    if (c == '"') {
        scan_string();
        return;
    }

    switch (c) {
        case '=':
            if (match('=')) add_simple(TOKEN_EQUAL_EQUAL, "==");
            else add_simple(TOKEN_EQUAL, "=");
            break;

        case '!':
            if (match('=')) add_simple(TOKEN_BANG_EQUAL, "!=");
            else add_simple(TOKEN_BANG, "!");
            break;

        case '&':
            if (match('&')) add_simple(TOKEN_AND, "&&");
            else {
                tokens->had_error = 1;
                add_simple(TOKEN_ERROR, "&");
            }
            break;

        case '|':
            if (match('|')) add_simple(TOKEN_OR, "||");
            else {
                tokens->had_error = 1;
                add_simple(TOKEN_ERROR, "|");
            }
            break;

        case '>':
            if (match('=')) add_simple(TOKEN_GREATER_EQUAL, ">=");
            else add_simple(TOKEN_GREATER, ">");
            break;

        case '<':
            if (match('=')) add_simple(TOKEN_LESS_EQUAL, "<=");
            else add_simple(TOKEN_LESS, "<");
            break;

        case '+': add_simple(TOKEN_PLUS, "+"); break;
        case '-': add_simple(TOKEN_MINUS, "-"); break;
        case '*': add_simple(TOKEN_STAR, "*"); break;
        case '%': add_simple(TOKEN_PERCENT, "%"); break;
        case '/': add_simple(TOKEN_SLASH, "/"); break;

        case '(': add_simple(TOKEN_LEFT_PAREN, "("); break;
        case ')': add_simple(TOKEN_RIGHT_PAREN, ")"); break;
        case '{': add_simple(TOKEN_LEFT_BRACE, "{"); break;

        case '}':
            if (match('?')) add_simple(TOKEN_BLOCK_END, "}?");
            else add_simple(TOKEN_RIGHT_BRACE, "}");
            break;

        case ';': add_simple(TOKEN_SEMICOLON, ";"); break;
        case ',': add_simple(TOKEN_COMMA, ","); break;
        case ':': add_simple(TOKEN_COLON, ":"); break;

        default: {
            char bad[2] = {c, '\0'};
            tokens->had_error = 1;
            add_token(TOKEN_ERROR, bad, 1);
            break;
        }
    }
}

void lexer_scan(const char *text, TokenList *list) {
    if (list == NULL) return;

    memset(list, 0, sizeof(TokenList));

    if (text == NULL) {
        list->had_error = 1;
        return;
    }

    source = text;
    current = 0;
    line_number = 1;
    tokens = list;

    while (peek() != '\0' &&
           tokens->count < ZANG_MAX_TOKENS - 1) {
        scan_token();
    }

    add_simple(TOKEN_EOF, "");
}

const char *token_type_name(TokenType type) {
    switch (type) {
        case TOKEN_EOF: return "EOF";
        case TOKEN_IDENTIFIER: return "IDENTIFIER";
        case TOKEN_STRING: return "STRING";
        case TOKEN_NUMBER: return "NUMBER";
        case TOKEN_KEEP: return "KEEP";
        case TOKEN_GKEEP: return "GKEEP";
        case TOKEN_IKEEP: return "IKEEP";
        case TOKEN_BKEEP: return "BKEEP";
        case TOKEN_SAY: return "SAY";
        case TOKEN_TRUE: return "TRUE";
        case TOKEN_FALSE: return "FALSE";
        case TOKEN_NULL: return "NULL";
        case TOKEN_FUNC: return "FUNC";
        case TOKEN_RETURN: return "RETURN";
        case TOKEN_IF: return "IF";
        case TOKEN_ELSE: return "ELSE";
        case TOKEN_EQUAL: return "EQUAL";
        case TOKEN_EQUAL_EQUAL: return "EQUAL_EQUAL";
        case TOKEN_BANG: return "BANG";
        case TOKEN_BANG_EQUAL: return "BANG_EQUAL";
        case TOKEN_GREATER: return "GREATER";
        case TOKEN_GREATER_EQUAL: return "GREATER_EQUAL";
        case TOKEN_LESS: return "LESS";
        case TOKEN_LESS_EQUAL: return "LESS_EQUAL";
        case TOKEN_AND: return "AND";
        case TOKEN_OR: return "OR";
        case TOKEN_PLUS: return "PLUS";
        case TOKEN_MINUS: return "MINUS";
        case TOKEN_STAR: return "STAR";
        case TOKEN_SLASH: return "SLASH";
        case TOKEN_PERCENT: return "PERCENT";
        case TOKEN_LEFT_PAREN: return "LEFT_PAREN";
        case TOKEN_RIGHT_PAREN: return "RIGHT_PAREN";
        case TOKEN_LEFT_BRACE: return "LEFT_BRACE";
        case TOKEN_RIGHT_BRACE: return "RIGHT_BRACE";
        case TOKEN_SEMICOLON: return "SEMICOLON";
        case TOKEN_COMMA: return "COMMA";
        case TOKEN_COLON: return "COLON";
        case TOKEN_BLOCK_END: return "BLOCK_END";
        case TOKEN_ERROR: return "ERROR";
    }

    return "UNKNOWN";
}
