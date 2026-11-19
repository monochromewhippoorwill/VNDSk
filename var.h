#ifndef VAR_H
#define VAR_H
#include <stdbool.h>

struct varsList {
    char *var;
    char *val;
};

struct varsTable {
    struct varsList *contents;
    int count;
    int capacity;
};

struct labelPositions {
    int match;
    int count;
};

bool isInt(const char *str);

char *dupUnquoted(const char *qstr);

void cleanVarList(struct varsTable *list);

char *varLookup(const char *inputVar, const struct varsTable *table);

int varPosition(const char *inputVar, const struct varsTable *table);

struct labelPositions *labelInit(int srcSize);

struct varsTable *localTableInit(void);

struct varsTable *globalTableInit(void);

void varSet(const char *name, const char *value, struct varsTable *table);

void varAdd(const char *name, const char *value, struct varsTable *table);

#endif
