#ifndef VAR_H
#define VAR_H

struct varsList {
    char *var;
    char *val;
};

struct varsTable {
    struct varsList *contents;
    int count;
    int capacity;
};

void cleanVarList(struct varsTable *list);

#endif
