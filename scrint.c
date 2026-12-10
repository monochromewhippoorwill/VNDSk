#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "scrinfo.h"

// This command removes all leading and hanging WS from a line and splits it into a function and an argument

static void stripWSAndSplit(char *line, char **fun, char **arg) {
    while (*line == ' ' || *line == '\t') {
        line += 1;
    }
    size_t n = strlen(line);
    while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r' || line[n - 1] == ' ' || line[n - 1] == '\t')) {
        line[--n] = '\0';
    }
    char *argStart = strpbrk(line, " \t");
    if (*line == '\0') {
        *fun = line;
        *arg = line;
    } else if (argStart) {
        *argStart = '\0';
        *arg = argStart + 1;
        while (**arg == ' ' || **arg == '\t') {
            *arg = *arg + 1;
        }
        *fun = line;
    } else {
        *fun = line;
        *arg = line + strlen(line);
    }
}

//This command runs through the obtained functions and arguments and adds them to a usable list in a simplified format.
//Returns a 1 if it gets anything usable and returns a 0 if not. This is for the count variable
//"match" is a flexable integer that has a few uses:
// - Denoting what type of text output to use
// - Matching an IF to its FI
// - Matching any GOTOs to a LABEL

static int interpret_line(const char *fun, const char *arg, struct instructionsList *instList, int currentListPoint) {
    if (!strcmp(fun, "\0")){
        return 0;
    } else if (!strcmp(fun, "bgload")) {
        instList->cmd = BG;
        instList->match = -1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "setimg")) {
        instList->cmd = SI;
        instList->match = -1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "sound")) {
        instList->cmd = SO;
        instList->match = -1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "music")) {
        instList->cmd = MU;
        instList->match = -1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "text")) {
        if (*arg == '@') {
            instList->cmd = TE;
            instList->match = -2; //To designate it as a "nonpause" text
            instList->arg = strdup(arg + 1);
        } else if (*arg == '~') {
            instList->cmd = TE;
            instList->match = -4; //To designate it as a "nonpause empty" text
            instList->arg = strdup(arg);
        } else if (*arg == '!') {
            instList->cmd = TE;
            instList->match = -3; //To designate it as a "pause empty" text
            instList->arg = strdup(arg);
        } else {
            instList->cmd = TE;
            instList->match = -1;
            instList->arg = strdup(arg);
        }
    } else if (!strcmp(fun, "choice")) {
        instList->cmd = CH;
        instList->match = -1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "setvar")) {
        instList->cmd = SV;
        instList->match = -1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "gsetvar")) {
        instList->cmd = GV;
        instList->match = -1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "jump")) {
        instList->cmd = JP;
        instList->match = -1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "delay")) {
        instList->cmd = DL;
        instList->match = -1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "random")) {
        instList->cmd = RD;
        instList->match = -1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "label")) {
        int c = 0;
        int currentMaxMatch = -1;
        while (c != currentListPoint) {
            if ((instList[c - currentListPoint].cmd == GT || instList[c - currentListPoint].cmd == LB) && !strcmp(instList[c - currentListPoint].arg, arg)) {
                instList->cmd = LB;
                instList->match = instList[c - currentListPoint].match;
                instList->arg = strdup(arg);
                break;
            }
            if (instList[c - currentListPoint].match > currentMaxMatch) {
                currentMaxMatch = instList[c - currentListPoint].match;
            }
            c++;
        }
        instList->cmd = LB;
        instList->match = currentMaxMatch + 1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "goto")) {
        int c = 0;
        int currentMaxMatch = -1;
        while (c != currentListPoint) {
            if ((instList[c - currentListPoint].cmd == LB || instList[c - currentListPoint].cmd == GT) && !strcmp(instList[c - currentListPoint].arg, arg)) {
                instList->cmd = GT;
                instList->match = instList[c - currentListPoint].match;
                instList->arg = strdup(arg);
                break;
            }
            if (instList[c - currentListPoint].match > currentMaxMatch) {
                currentMaxMatch = instList[c - currentListPoint].match;
            }
            c++;
        }
        instList->cmd = GT;
        instList->match = currentMaxMatch + 1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "cleartext")) {
        if (*arg == '!') {
            instList->cmd = FCT;
            instList->match = -1;
            instList->arg = strdup(arg);
        } else {
            instList->cmd = CT;
            instList->match = -1;
            instList->arg = strdup(arg);
        }
    } else if (!strcmp(fun, "if")){
        int c = 0;
        int currentMaxMatch = -1;
        while (c != currentListPoint) {
            if (instList[c - currentListPoint].match > currentMaxMatch) {
                currentMaxMatch = instList[c - currentListPoint].match;
            }
            c++;
        }
        instList->cmd = IF;
        instList->match = currentMaxMatch + 1;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "fi")){
        int d = 0;
        int c = 0;
        while (d != -1) {
            c++;
            if (c > currentListPoint) {
                return 0; //Add some stupid crash handler here
            }
            if (instList[-c].cmd == IF) {
                d--;
            } else if (instList[-c].cmd == FI) {
                d++;
            }
        }
        instList->cmd = FI;
        instList->match = instList[-c].match;
        instList->arg = strdup(arg);
    } else if (!strcmp(fun, "endscript")) {
        instList->cmd = JP;
        instList->match = -1;
        instList->arg = strdup("main.scr");
    } else {
        //Probably print an error in the text part of the kindle screen, then move on. Just return for now.
        return 0;
    }
    if (!instList->arg) {
        perror("Failed to copy argument");
        return 0;
    }
    return 1;
}

void cleanInstructionsList(struct instructionsList *list, int count) {
    int i = 0;
    while (i < count) {
        free(list[i].arg);
        ++i;
    }
    free(list);
}

struct instructionsList *scrint(const char *scrFileLoc, int *outCount) {
    FILE *scrFile = fopen(scrFileLoc, "r");
    if (!scrFile) {
        perror("Scr didn't open, dingdong");
        *outCount = 0;
        return NULL;
    }
    char line[MAX_LINE];
    char *fun;
    char *arg;
    int count = 0;
    int capacity = 256;
    struct instructionsList *outputList = malloc(capacity * sizeof(struct instructionsList));
    if (outputList == NULL) {
        perror("Funky RAM Stuff");
        fclose(scrFile);
        *outCount = 0;
        return NULL;
    }
    while (fgets(line, sizeof line, scrFile)) {
        if (count == capacity) {
            capacity += capacity;
            struct instructionsList *bigList = realloc(outputList, capacity * sizeof(struct instructionsList));
            if (bigList == NULL) {
                perror("Funky RAM Stuff, but this time in the bigList part");
                fclose(scrFile);
                cleanInstructionsList(outputList, count);
                *outCount = 0;
                return NULL;
            }
            outputList = bigList;
        }
        if (!strchr(line, '\n') && !feof(scrFile)) {
            fprintf(stderr, "One of your lines is more than 1024 chars, please check.\n");
            cleanInstructionsList(outputList, count);
            *outCount = 0;
            fclose(scrFile);
            return NULL;
        }
        stripWSAndSplit(line, &fun, &arg);
        count += interpret_line(fun, arg, &outputList[count], count);
    }
    fclose(scrFile);
    *outCount = count;
    return outputList;
}
