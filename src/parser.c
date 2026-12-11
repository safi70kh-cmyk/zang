#include "parser.h"
#include "lexer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

static TokenList token_list;
static size_t current;
static ZEnvironment *environment;
static int had_error;

static Token *peek(void) {
    return &token_list.tokens[current];
}

static Token *previous(void) {
    return &token_list.tokens[current - 1];
}

static int check(TokenType type) {
    return peek()->type == type;
}

static Token *advance_token(void) {
    if (!check(TOKEN_EOF)) current++;
    return previous();
}

static int match(TokenType type) {
    if (!check(type)) return 0;
    advance_token();
    return 1;
}

static void report_error(const char *message) {
    if (had_error) return;

    fprintf(stderr, "Zang error (line %zu): %s\n",
            peek()->line, message);

    had_error = 1;
}

static int consume(TokenType type, const char *message) {
    if (check(type)) {
        advance_token();
        return 1;
    }

    report_error(message);
    return 0;
}

static ZValue make_null(void) {
    ZValue value = {0};
    value.type = Z_NULL;
    return value;
}

static ZValue make_number(double number) {
    ZValue value = {0};
    value.type = Z_NUMBER;
    value.data.number = number;
    return value;
}

static ZValue make_boolean(int boolean) {
    ZValue value = {0};
    value.type = Z_BOOL;
    value.data.boolean = boolean;
    return value;
}

static ZValue make_string(const char *string) {
    ZValue value = {0};
    value.type = Z_STRING;
    snprintf(value.data.string, ZANG_MAX_STRING, "%s", string);
    return value;
}

static int value_to_text(ZValue value, char *output, size_t size) {
    switch (value.type) {
        case Z_NULL:
            snprintf(output, size, "Null");
            return 1;

        case Z_NUMBER:
            snprintf(output, size, "%.15g", value.data.number);
            return 1;

        case Z_BOOL:
            snprintf(output, size, "%s",
                     value.data.boolean ? "True" : "False");
            return 1;

        case Z_STRING:
            snprintf(output, size, "%s", value.data.string);
            return 1;
    }

    return 0;
}

static ZValue parse_expression(void);
static ZValue parse_or(void);
static ZValue parse_and(void);
static ZValue parse_equality(void);
static ZValue parse_comparison(void);
static ZValue parse_term(void);
static ZValue parse_factor(void);
static ZValue parse_unary(void);

static ZValue parse_primary(void) {
    if (match(TOKEN_NUMBER)) {
        return make_number(strtod(previous()->lexeme, NULL));
    }

    if (match(TOKEN_STRING)) {
        return make_string(previous()->lexeme);
    }

    if (match(TOKEN_TRUE)) {
        return make_boolean(1);
    }

    if (match(TOKEN_FALSE)) {
        return make_boolean(0);
    }

    if (match(TOKEN_NULL)) {
        return make_null();
    }

    if (match(TOKEN_IDENTIFIER)) {
        const char *name = previous()->lexeme;
        const ZVariable *variable = zenv_get(environment, name);

        if (variable == NULL) {
            report_error("Undefined variable.");
            return make_null();
        }

        return variable->value;
    }

    if (match(TOKEN_LEFT_PAREN)) {
        ZValue value = parse_expression();

        consume(TOKEN_RIGHT_PAREN,
                "Expected ')' after expression.");

        return value;
    }

    report_error("Expected a value.");
    return make_null();
}

static ZValue parse_unary(void) {
    if (match(TOKEN_MINUS)) {
        ZValue value = parse_unary();

        if (value.type != Z_NUMBER) {
            report_error("Unary '-' requires a number.");
            return make_null();
        }

        return make_number(-value.data.number);
    }

    if (match(TOKEN_BANG)) {
        ZValue value = parse_unary();

        if (value.type != Z_BOOL) {
            report_error("'!' requires a Boolean value.");
            return make_null();
        }

        return make_boolean(!value.data.boolean);
    }

    return parse_primary();
}

static ZValue parse_factor(void) {
    ZValue left = parse_unary();

    while (match(TOKEN_STAR) ||
           match(TOKEN_SLASH) ||
           match(TOKEN_PERCENT)) {

        TokenType operator_type = previous()->type;
        ZValue right = parse_unary();

        if (left.type != Z_NUMBER || right.type != Z_NUMBER) {
            report_error("Arithmetic operators require numbers.");
            return make_null();
        }

        if ((operator_type == TOKEN_SLASH ||
             operator_type == TOKEN_PERCENT) &&
            right.data.number == 0.0) {
            report_error("Division or remainder by zero.");
            return make_null();
        }

        if (operator_type == TOKEN_STAR) {
            left = make_number(left.data.number * right.data.number);
        } else if (operator_type == TOKEN_SLASH) {
            left = make_number(left.data.number / right.data.number);
        } else {
            left = make_number(fmod(left.data.number,
                                    right.data.number));
        }
    }

    return left;
}

static ZValue parse_term(void) {
    ZValue left = parse_factor();

    while (match(TOKEN_PLUS) || match(TOKEN_MINUS)) {
        TokenType operator_type = previous()->type;
        ZValue right = parse_factor();

        if (left.type != Z_NUMBER || right.type != Z_NUMBER) {
            report_error("'+' and '-' require numbers.");
            return make_null();
        }

        if (operator_type == TOKEN_PLUS) {
            left = make_number(left.data.number + right.data.number);
        } else {
            left = make_number(left.data.number - right.data.number);
        }
    }

    return left;
}

static ZValue parse_comparison(void) {
    ZValue left = parse_term();

    while (match(TOKEN_GREATER) ||
           match(TOKEN_GREATER_EQUAL) ||
           match(TOKEN_LESS) ||
           match(TOKEN_LESS_EQUAL)) {

        TokenType operator_type = previous()->type;
        ZValue right = parse_term();

        if (left.type != Z_NUMBER || right.type != Z_NUMBER) {
            report_error("Comparisons require numbers.");
            return make_null();
        }

        double a = left.data.number;
        double b = right.data.number;
        int result = 0;

        switch (operator_type) {
            case TOKEN_GREATER: result = a > b; break;
            case TOKEN_GREATER_EQUAL: result = a >= b; break;
            case TOKEN_LESS: result = a < b; break;
            case TOKEN_LESS_EQUAL: result = a <= b; break;
            default: break;
        }

        left = make_boolean(result);
    }

    return left;
}

static int values_equal(ZValue a, ZValue b) {
    if (a.type != b.type) return 0;

    switch (a.type) {
        case Z_NULL:
            return 1;

        case Z_NUMBER:
            return a.data.number == b.data.number;

        case Z_BOOL:
            return a.data.boolean == b.data.boolean;

        case Z_STRING:
            return strcmp(a.data.string, b.data.string) == 0;
    }

    return 0;
}

static ZValue parse_equality(void) {
    ZValue left = parse_comparison();

    while (match(TOKEN_EQUAL_EQUAL) ||
           match(TOKEN_BANG_EQUAL)) {

        TokenType operator_type = previous()->type;
        ZValue right = parse_comparison();

        int result = values_equal(left, right);

        if (operator_type == TOKEN_BANG_EQUAL) {
            result = !result;
        }

        left = make_boolean(result);
    }

    return left;
}

static ZValue parse_and(void) {
    ZValue left = parse_equality();

    while (match(TOKEN_AND)) {
        ZValue right = parse_equality();

        if (left.type != Z_BOOL || right.type != Z_BOOL) {
            report_error("'&&' requires Boolean values.");
            return make_null();
        }

        left = make_boolean(
            left.data.boolean && right.data.boolean
        );
    }

    return left;
}

static ZValue parse_or(void) {
    ZValue left = parse_and();

    while (match(TOKEN_OR)) {
        ZValue right = parse_and();

        if (left.type != Z_BOOL || right.type != Z_BOOL) {
            report_error("'||' requires Boolean values.");
            return make_null();
        }

        left = make_boolean(
            left.data.boolean || right.data.boolean
        );
    }

    return left;
}

static ZValue parse_expression(void) {
    return parse_or();
}

static void print_interpolated(const char *string) {
    size_t i = 0;

    while (string[i] != '\0') {
        if (string[i] == '$' &&
            (isalpha((unsigned char)string[i + 1]) ||
             string[i + 1] == '_')) {

            char name[ZANG_MAX_NAME];
            size_t length = 0;
            size_t j = i + 1;

            while ((isalnum((unsigned char)string[j]) ||
                    string[j] == '_') &&
                   length < ZANG_MAX_NAME - 1) {
                name[length++] = string[j++];
            }

            name[length] = '\0';

            const ZVariable *variable = zenv_get(environment, name);

            if (variable != NULL) {
                char output[ZANG_MAX_STRING];
                value_to_text(variable->value, output, sizeof(output));
                printf("%s", output);
            } else {
                printf("%.*s", (int)(j - i), string + i);
            }

            i = j;
        } else {
            putchar(string[i]);
            i++;
        }
    }
}

static void print_value(ZValue value) {
    if (value.type == Z_STRING) {
        print_interpolated(value.data.string);
        putchar('\n');
        return;
    }

    char output[ZANG_MAX_STRING];

    if (value_to_text(value, output, sizeof(output))) {
        printf("%s\n", output);
    }
}

static void optional_semicolon(void) {
    match(TOKEN_SEMICOLON);
}

static void parse_declaration(void) {
    TokenType declaration_token = advance_token()->type;
    ZDeclaration declaration;

    switch (declaration_token) {
        case TOKEN_KEEP:
            declaration = Z_CONSTANT;
            break;

        case TOKEN_GKEEP:
            declaration = Z_GENERAL;
            break;

        default:
            return;
    }

    if (!consume(TOKEN_IDENTIFIER, "Expected a variable name.")) {
        return;
    }

    if (strlen(previous()->lexeme) >= ZANG_MAX_NAME) {
        report_error("Variable name is too long.");
        return;
    }

    char name[ZANG_MAX_NAME];
    memcpy(name, previous()->lexeme, strlen(previous()->lexeme) + 1);

    if (!consume(TOKEN_EQUAL, "Expected '=' after variable name.")) {
        return;
    }

    ZValue value = parse_expression();

    if (had_error) return;

    if (!zenv_declare(environment, name, declaration, value)) {
        report_error("Could not declare variable. It may already exist.");
        return;
    }

    optional_semicolon();
}

static void parse_assignment(void) {
    Token *name_token = advance_token();
    if (strlen(name_token->lexeme) >= ZANG_MAX_NAME) {
        report_error("Variable name is too long.");
        return;
    }

    char name[ZANG_MAX_NAME];
    memcpy(name, name_token->lexeme, strlen(name_token->lexeme) + 1);

    if (!consume(TOKEN_EQUAL, "Expected '=' after variable name.")) {
        return;
    }

    ZValue value = parse_expression();

    if (had_error) return;

    if (!zenv_assign(environment, name, value)) {
        report_error("Could not assign variable. It may not exist, may be constant, or may have the wrong type.");
        return;
    }

    optional_semicolon();
}

static void parse_say(void) {
    advance_token();

    if (!consume(TOKEN_LEFT_PAREN, "Expected '(' after say.")) {
        return;
    }

    ZValue value = parse_expression();

    if (!consume(TOKEN_RIGHT_PAREN, "Expected ')' after expression.")) {
        return;
    }

    optional_semicolon();

    if (!had_error) {
        print_value(value);
    }
}

static void parse_statement(void) {
    if (check(TOKEN_KEEP) || check(TOKEN_GKEEP)) {
        parse_declaration();
        return;
    }

    if (check(TOKEN_SAY)) {
        parse_say();
        return;
    }

    if (check(TOKEN_IDENTIFIER)) {
        parse_assignment();
        return;
    }

    report_error("Unknown statement.");
}

int parser_execute(const char *source, ZEnvironment *env) {
    if (source == NULL || env == NULL) return 0;

    lexer_scan(source, &token_list);

    if (token_list.had_error) {
        fprintf(stderr, "Zang error: Invalid source code.\n");
        return 0;
    }

    current = 0;
    environment = env;
    had_error = 0;

    while (!check(TOKEN_EOF) && !had_error) {
        size_t before = current;

        parse_statement();

        if (current == before && !had_error) {
            report_error("Parser could not continue.");
        }
    }

    return !had_error;
}
