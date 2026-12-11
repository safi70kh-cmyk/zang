
#include <stdio.h>
#include "lexer.h"

int main(void) {

    const char *source =
        "keep appName = \"Zang\";\n"
        "gKeep age = 16;\n"
        "bKeep active = True;\n"
        "say(\"Hello!\");\n"
        "?func greet() {}?";

    TokenList tokens;

    lexer_scan(source, &tokens);

    if (tokens.had_error) {
        printf("Lexer error!\n");
        return 1;
    }

    for (size_t i = 0; i < tokens.count; i++) {
        printf("%-16s | %s\n",
            token_type_name(tokens.tokens[i].type),
            tokens.tokens[i].lexeme);
    }

    return 0;
}

