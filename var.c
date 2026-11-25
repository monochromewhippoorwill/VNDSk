#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "var.h"

bool isInt(const char *str) {
    size_t i = 0;
    size_t len = strlen(str);
    if (str[i] == '-') {
        i++;
    }
    if (!isdigit((unsigned char)str[i])) {
        return false;
    }
    while (i<len) {
        if (!isdigit((unsigned char)str[i])) {
            return false;
        }
        ++i;
    }
    return true;
}

char *dupUnquoted(const char *qstr) {
    size_t len = strlen(qstr);
    if (len >= 2 && qstr[0] == '"' && qstr[len - 1] == '"') {
        return strndup(qstr + 1, len - 2);
    }
    return strdup(qstr);
}

void cleanVarList(struct varsTable *table) {
    if (!table) {
        return;
    }
    int i = 0;
    while (i < table->count) {
        free(table->contents[i].var);
        free(table->contents[i].val);
        ++i;
    }
    free(table->contents);
    free(table);
}

char *varLookup(const char *inputVar, const struct varsTable *table) {
    int i = 0;
    while (i < table->count) {
        if (!strcmp(inputVar, table->contents[i].var)) {
            return table->contents[i].val;
        }
        ++i;
    }
    return NULL;
}

int varPosition(const char *inputVar, const struct varsTable *table) {
    int i = 0;
    while (i < table->count) {
        if (!strcmp(inputVar, table->contents[i].var)) {
            return i;
        }
        ++i;
    }
    return -1;
}

struct labelPositions *labelInit(int srcSize) {
    int capacity = srcSize;
    struct labelPositions *outputList = malloc(capacity * sizeof(struct labelPositions));
    if (outputList == NULL) {
        perror("Funky RAM Stuff, initializing label list");
        return NULL;
    }
    return outputList;
}

struct varsTable *localTableInit(void) {
    int capacity = 128;
    struct varsList *outputList = malloc(capacity * sizeof(struct varsList));
    if (outputList == NULL) {
        perror("Funky RAM Stuff, initializing local list");
        return NULL;
    }
    outputList[0].var = strdup("selected");
    outputList[0].val = strdup("1");
    struct varsTable *outputTable = malloc(sizeof(struct varsTable));
    if (!outputTable || !outputList[0].var || !outputList[0].val) {
        perror("Funky RAM Stuff, initializing local table");
        free(outputList[0].var);
        free(outputList[0].val);
        free(outputList);
        return NULL;
    }
    outputTable->contents = outputList;
    outputTable->count = 1;
    outputTable->capacity = capacity;
    return outputTable;
}


struct varsTable *globalTableInit(void) {
    int capacity = 64;
    struct varsList *outputList = malloc(capacity * sizeof(struct varsList));
    if (outputList == NULL) {
        perror("Funky RAM Stuff, initializing global list");
        return NULL;
    }
    struct varsTable *outputTable = malloc(sizeof(struct varsTable));
    if (outputTable == NULL) {
        perror("Funky RAM Stuff, initializing global table");
        free(outputList);
        return NULL;
    }
    outputTable->contents = outputList;
    outputTable->count = 0;
    outputTable->capacity = capacity;
    return outputTable;
}

void varSet(const char *name, const char *value, struct varsTable *table) {
    int thereAlreadyPosition = varPosition(name, table);
    if (thereAlreadyPosition == -1) {
        if (table->count == table->capacity){
            int newCapacity = 2 * table->capacity;
            struct varsList *bigList = realloc(table->contents, newCapacity * sizeof(struct varsList));
            if (bigList == NULL) {
                perror("Funky RAM Stuff, but this time in the bigVarList part");
                return;
            }
            table->capacity = newCapacity;
            table->contents = bigList;
        }
        char *newVar = strdup(name);
        char *newVal = dupUnquoted(value);
        if (!newVar || !newVal) {
            free(newVar);
            free(newVal);
            perror("Funky RAM Stuff, adding to var table");
            return;
        }
        table->contents[table->count].var = newVar;
        table->contents[table->count].val = newVal;
        fprintf(stderr, "var %s: %s\n", name, newVal);
        table->count += 1;
    } else {
        char *newVal = dupUnquoted(value);
        if (!newVal) {
            perror("Funky RAM Stuff, changing var val");
            return;
        }
        fprintf(stderr, "var %s: %s -> %s\n", name, table->contents[thereAlreadyPosition].val, newVal);
        free(table->contents[thereAlreadyPosition].val);
        table->contents[thereAlreadyPosition].val = newVal;
    }
    return;
}

void varAdd(const char *name, const char *value, struct varsTable *table) {
    char *clean = dupUnquoted(value);
    if (!clean) {
        perror("Funky RAM Stuff, removing potential quotes");
        return;
    }
    int thereAlreadyPosition = varPosition(name, table);
    if (thereAlreadyPosition == -1) {
        varSet(name, value, table);
        free(clean);
        return;
    }
    if (!isInt(table->contents[thereAlreadyPosition].val) || !isInt(clean)) {
        int oldBuffer = strlen(table->contents[thereAlreadyPosition].val);
        size_t newBuffer = oldBuffer + strlen(clean) + 1;
        char *temp = realloc(table->contents[thereAlreadyPosition].val, newBuffer);
        if (!temp) {
            perror("Funky RAM Stuff, cat var val str");
            free(clean);
            return;
        }
        table->contents[thereAlreadyPosition].val = temp;
        strcat(table->contents[thereAlreadyPosition].val, clean);
        fprintf(stderr, "var %s: %.*s -> %s\n", name, oldBuffer, table->contents[thereAlreadyPosition].val, table->contents[thereAlreadyPosition].val);
        free(clean);
        return;
    }
    int ogInt = strtol(table->contents[thereAlreadyPosition].val, NULL, 10);
    int newInt = strtol(clean, NULL, 10);
    int newValInt = ogInt + newInt;
    size_t newBuffer = snprintf(NULL, 0, "%d", newValInt) + 1;
    char *newVal = malloc(newBuffer);
    if (!newVal) {
        perror("Funky RAM Stuff, plus var val int");
        free(clean);
        return;
    }
    snprintf(newVal, newBuffer, "%d", newValInt);
    fprintf(stderr, "var %s: %s -> %s\n", name, table->contents[thereAlreadyPosition].val, newVal);
    free(table->contents[thereAlreadyPosition].val);
    table->contents[thereAlreadyPosition].val = newVal;
    free(clean);
    return;
}
