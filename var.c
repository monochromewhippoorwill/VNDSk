#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "var.h"

void cleanVarList(struct varsTable *table) {
    int i = 0;
    while (i < table->count) {
        free(table->contents[i].var);
        free(table->contents[i].val);
        ++i;
    }
    free(table->contents);
    free(table);
}

char *varLookup(char *inputVar, const struct varsTable *table) {
    int i = 0;
    while (i < table->count) {
        if (!strcmp(inputVar, table->contents->var[i])) {
            return table->contents->val[i];
        }
        ++i;
    }
    return "0";
}
