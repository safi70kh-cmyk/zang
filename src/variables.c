
#include "variables.h"

#include <string.h>
#include <math.h>

void zenv_init(ZEnvironment *env) {
    memset(env, 0, sizeof(ZEnvironment));
}

static int valid_type(ZDeclaration declaration, ZValue value) {

    switch (declaration) {

        case Z_INTEGER:
            return value.type == Z_NUMBER &&
                   floor(value.data.number) == value.data.number;

        case Z_BOOLEAN:
            return value.type == Z_BOOL;

        case Z_GENERAL:
        case Z_CONSTANT:
            return 1;

        default:
            return 0;
    }
}

int zenv_declare(
    ZEnvironment *env,
    const char *name,
    ZDeclaration declaration,
    ZValue value
) {
    if (!env || !name || strlen(name) >= ZANG_MAX_NAME)
        return 0;

    if (zenv_get(env, name))
        return 0;

    if (env->count >= ZANG_MAX_VARIABLES)
        return 0;

    if (!valid_type(declaration, value))
        return 0;

    ZVariable *variable = &env->items[env->count++];

    strcpy(variable->name, name);
    variable->value = value;
    variable->declaration = declaration;
    variable->used = 1;

    return 1;
}

int zenv_assign(
    ZEnvironment *env,
    const char *name,
    ZValue value
) {
    if (!env || !name)
        return 0;

    for (size_t i = 0; i < env->count; i++) {

        ZVariable *variable = &env->items[i];

        if (!variable->used ||
            strcmp(variable->name, name) != 0)
            continue;

        if (variable->declaration == Z_CONSTANT)
            return 0;

        if (!valid_type(variable->declaration, value))
            return 0;

        variable->value = value;

        return 1;
    }

    return 0;
}

const ZVariable *zenv_get(
    const ZEnvironment *env,
    const char *name
) {
    if (!env || !name)
        return NULL;

    for (size_t i = 0; i < env->count; i++) {

        const ZVariable *variable = &env->items[i];

        if (variable->used &&
            strcmp(variable->name, name) == 0)
            return variable;
    }

    return NULL;
}

