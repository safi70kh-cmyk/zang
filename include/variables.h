
#ifndef ZANG_VARIABLES_H
#define ZANG_VARIABLES_H

#include <stddef.h>

#define ZANG_MAX_VARIABLES 256
#define ZANG_MAX_STRING 1024
#define ZANG_MAX_NAME 64

typedef enum {
    Z_NULL,
    Z_NUMBER,
    Z_STRING,
    Z_BOOL
} ZType;

typedef enum {
    Z_GENERAL,
    Z_INTEGER,
    Z_BOOLEAN,
    Z_CONSTANT
} ZDeclaration;

typedef struct {
    ZType type;

    union {
        double number;
        char string[ZANG_MAX_STRING];
        int boolean;
    } data;

} ZValue;

typedef struct {
    char name[ZANG_MAX_NAME];
    ZValue value;
    ZDeclaration declaration;
    int used;
} ZVariable;

typedef struct {
    ZVariable items[ZANG_MAX_VARIABLES];
    size_t count;
} ZEnvironment;

void zenv_init(ZEnvironment *env);

int zenv_declare(
    ZEnvironment *env,
    const char *name,
    ZDeclaration declaration,
    ZValue value
);

int zenv_assign(
    ZEnvironment *env,
    const char *name,
    ZValue value
);

const ZVariable *zenv_get(
    const ZEnvironment *env,
    const char *name
);

#endif

