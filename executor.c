#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "vndskinfo.h"

struct labelPositions {
    int match;
    int count;
};

struct splitArg {
    char *A1;
    char *A2;
    char *A3;
};

//This function needs to be rewritten when I get my varlookup functions up-and-running. (Todo next)

struct splitArg *copyArg(const char *arg, const struct varsTable *localTable, const struct varsTable *globalTable) {
    size_t arglen = strlen(arg);
    char newArg[MAX_LINE * 2];
    struct splitArg *OutArg = malloc(sizeof(struct splitArg));
    size_t i = 0;
    int j = 0;
    while (i < arglen) {
        if (arg[i] == '$') {
            char *endOfVar = strpbrk(&arg[i + 1], " |");
            if (endOfVar) {
                size_t varLen = endOfVar - &arg[i + 1];
                int k = 0;
                while (k < localTable->count) {
                    if (!strncmp(localTable->contents[k].var, &arg[i + 1], varLen) && strlen(localTable->contents[k].var) == varLen) {
                        strcpy(&newArg[j], localTable->contents[k].val);
                        j += strlen(localTable->contents[k].val);
                        k = localTable->count;
                    } else if (k + 1 == localTable->count) {
                        int l = 0;
                        while (l < globalTable->count) {
                            if (!strncmp(globalTable->contents[l].var, &arg[i + 1], varLen) && strlen(globalTable->contents[l].var) == varLen) {
                                strcpy(&newArg[j], globalTable->contents[l].val);
                                j += strlen(globalTable->contents[l].val);
                                l = globalTable->count;
                            } else if (l + 1 == globalTable->count) {
                                newArg[j] = '0';
                                ++j;
                                ++l;
                            } else {
                                ++l;
                            }
                        }
                        ++k;
                    } else {
                        ++k;
                    }
                }
                i += varLen;
            } else {
                int k = 0;
                while (k < localTable->count) {
                    if (!strcmp(localTable->contents[k].var, &arg[i + 1])) {
                        strcpy(&newArg[j], localTable->contents[k].val);
                        j += strlen(localTable->contents[k].val);
                        k = localTable->count;
                    } else if (k + 1 == localTable->count) {
                        int l = 0;
                        while (l < globalTable->count) {
                            if (!strcmp(globalTable->contents[l].var, &arg[i + 1])) {
                                strcpy(&newArg[j], globalTable->contents[l].val);
                                j += strlen(globalTable->contents[l].val);
                                l = globalTable->count;
                            } else if (l + 1 == globalTable->count) {
                                newArg[j] = '0';
                                ++j;
                                ++l;
                            } else {
                                ++l;
                            }
                        }
                        ++k;
                    } else {
                        ++k;
                    }
                }
                i = arglen;
            }
        } else {
            newArg[j] = arg[i];
            ++j;
        }
        ++i;
    }
    newArg[j] = '\0';
    OutArg->A1 = strdup(newArg);
    OutArg->A2 = OutArg->A1 + strlen(newArg);
    OutArg->A3 = OutArg->A1 + strlen(newArg);
    return OutArg;
}

// This part takes an argument (in the form of a splitArg with A2 and A3 pointing to the terminator of A1, probably from the previous function) and splits it into 1-3 parts
// It is ONLY to be used on commands that need it, found on the wiki.
// Right now, it will fail if there is more than one space in a row. This isn't something I've seen in any VNDS novel, but it is worth noting if anyone does any ports in the future.

void splitArgIntoTwoOrThree(struct splitArg *arg) {
    char *space;
    if (arg->A1[0] == '\"') { // Just in case the beginning Arg is a string, which could, theoretically, contain a space.
        char *stringJIC = strchr(arg->A1 + 1, '\"');
        if (!stringJIC) {
            space = strchr(arg->A1, ' ');
        } else {
            space = strchr(stringJIC, ' ');
        }
    } else {
        space = strchr(arg->A1, ' ');
    }
    if (space) {
        *space = '\0';
        arg->A2 = space + 1;
        space = strchr(space + 1, ' ');
        if (space) {
            *space = '\0';
            arg->A3 = space + 1;
        }
    }
    return;
}

// This code "walks" past any function until it his the Label or the Fi it needs to, while also noting any labels it needs to.
// It should *only* be called by the IF and GOTO blocks.

void walker(int *count, const struct instructionsList *list, const int listSize, struct labelPositions *LP, int *currentNumberofLabels) {
    if (list[*count].cmd == GT) {
        int i = 0;
        while (i < *currentNumberofLabels) {
            if (list[*count].match == LP[i].match) {
                *count = LP[i].count;
                return;
            }
            ++i;
        }
        i = *count + 1;
        while (i < listSize) {
            if (list[i].cmd == LB) {
                int j = 0;
                int thereAlready = 0;
                while (j < *currentNumberofLabels) {
                    if (list[i].match == LP[j].match) {
                        thereAlready = 1;
                        break;
                    }
                    ++j;
                }
                if (!thereAlready) {
                    LP[*currentNumberofLabels].match = list[i].match;
                    LP[*currentNumberofLabels].count = i;
                    *currentNumberofLabels += 1;
                }
                if (list[i].match == list[*count].match) {
                    *count = i;
                    return;
                }
            }
            ++i;
        }
        fprintf(stderr, "Missing label, ignoring\n");
        return;
    } else if (list[*count].cmd == IF) {
        int i = *count + 1;
        while (i < listSize) {
            if (list[i].cmd == LB) {
                int j = 0;
                int thereAlready = 0;
                while (j < *currentNumberofLabels) {
                    if (list[i].match == LP[j].match) {
                        thereAlready = 1;
                        break;
                    }
                    ++j;
                }
                if (!thereAlready) {
                    LP[*currentNumberofLabels].match = list[i].match;
                    LP[*currentNumberofLabels].count = i;
                    *currentNumberofLabels += 1;
                }
            } else if (list[i].cmd == FI && list[i].match == list[*count].match) {
                *count = i;
                return;
            }
            ++i;
        }
        fprintf(stderr, "Missing fi, ignoring\n");
        return;
    } else {
        fprintf(stderr, "https://youtu.be/5IsSpAOD6K8?t=51\n");
        return;
    }
}

void executor(struct vnState *currentState) {


}
