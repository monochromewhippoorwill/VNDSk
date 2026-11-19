#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include <stdbool.h>
#include "vndskinfo.h"

struct splitArg {
    char *A1;
    char *A2;
    char *A3;
};

struct splitArg *copyArg(const char *arg, const struct varsTable *localTable, const struct varsTable *globalTable) {
    size_t arglen = strlen(arg);
    char newArg[MAX_LINE * 4];
    struct splitArg *OutArg = malloc(sizeof(struct splitArg));
    size_t i = 0;
    int j = 0;
    while (i < arglen) {
        if (arg[i] == '$' && arg[i + 1] != '$') {
            char *endOfVar = strpbrk(&arg[i + 1], " |}");
            if (endOfVar) {
                size_t varLen = endOfVar - &arg[i + 1];
                char var[varLen + 1];
                strncpy(var, &arg[i + 1], varLen);
                var[varLen] = '\0';
                char *val = varLookup(var, localTable);
                if (!val) {
                    val = varLookup(var, globalTable);
                }
                if (val) {
                    size_t k = 0;
                    while (k < strlen(val)) {
                        newArg[j] = val[k];
                        ++j;
                        ++k;
                    }
                }
                i += varLen;
                if (arg[i + 1] == '}') {
                    ++i;
                }
            } else {
                size_t varLen = strlen(&arg[i + 1]);
                char var[varLen + 1];
                strncpy(var, &arg[i + 1], varLen);
                var[varLen] = '\0';
                char *val = varLookup(var, localTable);
                if (!val) {
                    val = varLookup(var, globalTable);
                }
                if (val) {
                    size_t k = 0;
                    while (k < strlen(val)) {
                        newArg[j] = val[k];
                        ++j;
                        ++k;
                    }
                }
                i = arglen;
            }
        } else if (arg[i] == '$' && arg[i + 1] == '$') {
            newArg[j] = '$';
            ++j;
            ++i;
        } else if (arg[i] == '{' && arg[i + 1] == '$') {
            ++i;
            continue;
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
    if (arg->A1[0] == '\"') { // Probably pointless, as I don't think any function that would call this can open with a string.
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

int executor(struct vnState *currentState) {
    int outputPause = 0;
    int i = currentState->currentScriptPoint;
    switch (currentState->script[i].cmd) {
        case BG: {
            //load BG Image
            struct splitArg *bgArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            splitArgIntoTwoOrThree(bgArg);
            if (!strcmp(bgArg->A2, "")) {
                printf("Background Image %sbackground/%s with %s frames\n", currentState->novelPath, bgArg->A1, "16");
            } else {
                printf("Background Image %sbackground/%s with %s frames\n", currentState->novelPath, bgArg->A1, bgArg->A2);
            }
            free(bgArg->A1);
            free(bgArg);
            break;
        }

        case SI: {
            //Put an image in the foreground
            struct splitArg *siArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            splitArgIntoTwoOrThree(siArg);
            printf("Foreground Image %sforeground/%s at x=%s and y=%s\n", currentState->novelPath, siArg->A1, siArg->A2, siArg->A3);
            free(siArg->A1);
            free(siArg);
            break;
        }

        case SO: {
            //Play a sound (Will probably not do anything for a while, currently debug text)
            struct splitArg *soArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            splitArgIntoTwoOrThree(soArg);
            if (!strcmp(soArg->A1, "~")) {
                printf("Stop sound\n");
            } else {
                printf("Playing sound file %ssound/%s %s times\n", currentState->novelPath, soArg->A1, soArg->A2);
            }
            free(soArg->A1);
            free(soArg);
            break;
        }

        case MU: {
            //Play some music (Will probably not do anything for a while, currently debug text)
            struct splitArg *muArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            if (!strcmp(muArg->A1, "~")) {
                printf("Stop music\n");
            } else {
                printf("Playing music file %ssound/%s\n", currentState->novelPath, muArg->A1);
            }
            free(muArg->A1);
            free(muArg);
            break;
        }

        case TE: {
            struct splitArg *text = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            if (currentState->script[i].match == -1 || currentState->script[i].match == -3) {
                outputPause = 1;
            }
            if (currentState->script[i].match == -3 || currentState->script[i].match == -4) {
                printf("\n");
            } else {
                printf("%s\n", text->A1);
            }
            free(text->A1);
            free(text);
            break;
        }

//        case CH:{
            //The dreaded choice function. Until we figure this out, I'll probably add some placeholder that just automatically selects 1.
//            struct splitArg *choice = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
//
//            break;
//        }

        case CH: {
            struct splitArg *chArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);

            int optionCount = 1;
            for (char *p = chArg->A1; *p; p++) {
                if (*p == '|') {
                    optionCount++;
                }
            }

            char **options = malloc(optionCount * sizeof(char *));
            if (!options) {
                perror("Funky RAM Stuff, choice options");
                free(chArg->A1);
                free(chArg);
                break;
            }

            int k = 0;
            char *start = chArg->A1;
            while (1) {
                options[k] = start;
                k++;
                char *bar = strchr(start, '|');
                if (!bar) {
                    break;
                }
                *bar = '\0';
                start = bar + 1;
            }

            for (int n = 0; n < optionCount; n++) {
                printf("%d) %s\n", n + 1, options[n]);
            }

            free(options);
            free(chArg->A1);
            free(chArg);

            int pick = 0;
            while (1) {
                printf("Choose 1-%d: ", optionCount);
                fflush(stdout);
                char inputLine[64];
                if (!fgets(inputLine, sizeof inputLine, stdin)) {
                    printf("\n(no input, picking 1)\n");
                    pick = 1;
                    break;
                }
                char *end;
                long n = strtol(inputLine, &end, 10);
                if (end != inputLine && (*end == '\n' || *end == '\0') && n >= 1 && n <= optionCount) {
                    pick = (int)n;
                    break;
                }
                printf("Please enter a number from 1 to %d.\n", optionCount);
            }
            char pickStr[16];
            snprintf(pickStr, sizeof pickStr, "%d", pick);
            varSet("selected", pickStr, currentState->local);
            break;
        }

        case SV: {
            struct splitArg *svArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            splitArgIntoTwoOrThree(svArg);
            if (!strcmp(svArg->A1, "~") && !strcmp(svArg->A2, "~")) {
                cleanVarList(currentState->local);
                currentState->local = localTableInit();
                free(svArg->A1);
                free(svArg);
                break;
            }
            if (!strcmp(svArg->A2, "=")) {
                char *cur3;
                if (svArg->A3[0] != '"' && !isInt(svArg->A3)) {
                    cur3 = varLookup(svArg->A3, currentState->local);
                    if(!cur3) {
                        cur3 = "0";
                    }
                } else {
                    cur3 = svArg->A3;
                }
                varSet(svArg->A1, cur3, currentState->local);
            } else if (!strcmp(svArg->A2, "+")) {
                char *cur3;
                if (svArg->A3[0] != '"' && !isInt(svArg->A3)) {
                    cur3 = varLookup(svArg->A3, currentState->local);
                    if(!cur3) {
                        cur3 = "0";
                    }
                } else {
                    cur3 = svArg->A3;
                }
                varAdd(svArg->A1, cur3, currentState->local);
            } else if (!strcmp(svArg->A2, "-")) {
                char *cur = varLookup(svArg->A1, currentState->local);
                if(!cur) {
                    cur = "0";
                }
                char *cur3;
                if (svArg->A3[0] != '"' && !isInt(svArg->A3)) {
                    cur3 = varLookup(svArg->A3, currentState->local);
                    if(!cur3) {
                        cur3 = "0";
                    }
                } else {
                    cur3 = svArg->A3;
                }
                if (!isInt(cur) || !isInt(cur3)) {
                    fprintf(stderr, "Can't subtract from a str, sorry.\n");
                } else {
                    int subtractA3Int = strtol(svArg->A3, NULL, 10);
                    subtractA3Int = -subtractA3Int;
                    size_t newBuffer = snprintf(NULL, 0, "%d", subtractA3Int) + 1;
                    char *newA3 = malloc(newBuffer);
                    if (!newA3) {
                        perror("Funky RAM Stuff, minus var val int");
                        free(svArg->A1);
                        free(svArg);
                        break;
                    }
                    snprintf(newA3, newBuffer, "%d", subtractA3Int);
                    varAdd(svArg->A1, newA3, currentState->local);
                    free(newA3);
                }
            } else {
                fprintf(stderr, "Improper operation.\n");
            }
            free(svArg->A1);
            free(svArg);
            break;
        }

        case GV: {
            struct splitArg *svArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            splitArgIntoTwoOrThree(svArg);
            if (!strcmp(svArg->A2, "=")) {
                varSet(svArg->A1, svArg->A3, currentState->global);
            } else if (!strcmp(svArg->A2, "+")) {
                varAdd(svArg->A1, svArg->A3, currentState->global);
            } else if (!strcmp(svArg->A2, "-")) {
                char *cur = varLookup(svArg->A1, currentState->global);
                if(!cur) {
                    cur = "0";
                }
                if (!isInt(cur) || !isInt(svArg->A3)) {
                    fprintf(stderr, "Can't subtract from a str, sorry.\n");
                } else {
                    int subtractA3Int = strtol(svArg->A3, NULL, 10);
                    subtractA3Int = -subtractA3Int;
                    size_t newBuffer = snprintf(NULL, 0, "%d", subtractA3Int) + 1;
                    char *newA3 = malloc(newBuffer);
                    if (!newA3) {
                        perror("Funky RAM Stuff, minus var val int");
                        free(svArg->A1);
                        free(svArg);
                        break;
                    }
                    snprintf(newA3, newBuffer, "%d", subtractA3Int);
                    varAdd(svArg->A1, newA3, currentState->global);
                    free(newA3);
                }
            } else {
                fprintf(stderr, "Improper operation.\n");
            }
            free(svArg->A1);
            free(svArg);
            break;
        }

        case JP: {
            struct splitArg *jpArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            splitArgIntoTwoOrThree(jpArg);
            char scrPath[strlen(currentState->novelPath) + strlen(jpArg->A1) + 8];
            snprintf(scrPath, sizeof scrPath, "%sscript/%s", currentState->novelPath, jpArg->A1);
            int newScriptSize = 0;
            struct instructionsList *newScript = scrint(scrPath, &newScriptSize);
            if (!newScript) {
                fprintf(stderr, "Failed to initialize jump script!\n");
                free(jpArg->A1);
                free(jpArg);
                break;
            }
            if (strlen(jpArg->A2) > 0) {
                int i = 0;
                int found = 0;
                int foundMatch = -1;
                while (i < newScriptSize) {
                    if (newScript[i].cmd == LB && !strcmp(newScript[i].arg, jpArg->A2)) {
                        found = 1;
                        foundMatch = newScript[i].match;
                        break;
                    }
                    ++i;
                }
                if (found) {
                    struct instructionsList *bigList = realloc(newScript, (newScriptSize + 1) * sizeof(struct instructionsList));
                    if (!bigList) {
                        perror("Failed to initialize jump goto List, ignoring goto");
                    } else {
                        newScript = bigList;
                        memmove(&newScript[1], &newScript[0], newScriptSize * sizeof(struct instructionsList));
                        newScript[0].cmd = GT;
                        newScript[0].match = foundMatch;
                        newScript[0].arg = strdup(jpArg->A2);
                        if (!newScript[0].arg) {
                            perror("Failed to initialize jump goto List passed point of no return, goto might not work");
                        }
                    newScriptSize += 1;
                    }
                } else {
                    fprintf(stderr, "Jump goto arg not found, ignoring.");
                }
            }
            cleanInstructionsList(currentState->script, currentState->scriptSize);
            currentState->script = newScript;
            currentState->scriptSize = newScriptSize;
            i = -1;
            free(currentState->scriptName);
            currentState->scriptName = strdup(jpArg->A1);
            free(currentState->labels);
            currentState->labels = labelInit(currentState->scriptSize);
            currentState->labelCount = 0;
            free(jpArg->A1);
            free(jpArg);
            break;
        }

        case DL:
            //Delay (Will probably not do anything for a while)
            break;

        case RD: {
            static int randSeedExists = 0;
            if (!randSeedExists) {
                srand(time(NULL));
                randSeedExists = 1;
            }
            struct splitArg *randArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            splitArgIntoTwoOrThree(randArg);
            if(!isInt(randArg->A2) || !isInt(randArg->A3)) {
                fprintf(stderr, "Improper rand operator\n");
                free(randArg->A1);
                free(randArg);
                break;
            }
            int A2 = strtol(randArg->A2, NULL, 10);
            int A3 = strtol(randArg->A3, NULL, 10);
            if (A3 < A2) {
                fprintf(stderr, "Improper rand operator (A3 > A2)\n");
                free(randArg->A1);
                free(randArg);
                break;
            }
            int randVal = A2 + rand() % (A3 - A2 + 1);
            char *newVal;
            if (strlen(randArg->A3) >= strlen(randArg->A2)) {
                snprintf(randArg->A3, strlen(randArg->A3) + 1, "%d", randVal);
                newVal = randArg->A3;
            } else {
                snprintf(randArg->A2, strlen(randArg->A2) + 1, "%d", randVal);
                newVal = randArg->A2;
            }
            char *globCheck = varLookup(randArg->A1, currentState->global);
            if (globCheck) {
                varSet(randArg->A1, newVal, currentState->global);
            } else {
                varSet(randArg->A1, newVal, currentState->local);
            }
            free(randArg->A1);
            free(randArg);
            break;
        }

        case LB: {
            int j = 0;
            int thereAlready = 0;
            while (j < currentState->labelCount) {
                if (currentState->script[i].match == currentState->labels[j].match) {
                    thereAlready = 1;
                    break;
                }
                ++j;
            }
            if (!thereAlready) {
                currentState->labels[currentState->labelCount].match = currentState->script[i].match;
                currentState->labels[currentState->labelCount].count = i;
                currentState->labelCount += 1;
            }
            break;
        }

        case GT: //goto
            walker(&i, currentState->script, currentState->scriptSize, currentState->labels, &currentState->labelCount);
            break;

        case CT:
            //Cleartext (right now just terminal)
            system("clear");
            break;

        case FCT:
            //fullcleartext (right now just terminal)
            system("clear");
            break;

        case IF: {
            char *tmp;
            struct splitArg *ifArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            splitArgIntoTwoOrThree(ifArg);
            tmp = ifArg->A1;
            char *newA3 = varLookup(ifArg->A3, currentState->local);
            if (!newA3) {
                newA3 = varLookup(ifArg->A3, currentState->global);
            }
            if (newA3) {
                ifArg->A3 = newA3;
            }
            char *newA1 = varLookup(ifArg->A1, currentState->local);
            if (!newA1) {
                newA1 = varLookup(ifArg->A1, currentState->global);
            }
            if (newA1) {
                ifArg->A1 = newA1;
            }
            if (!newA1 && !isInt(ifArg->A1) && isInt(ifArg->A3)) {
                ifArg->A1 = "0";
            }
            if (!newA1 && !isInt(ifArg->A3) && isInt(ifArg->A1)) {
                ifArg->A1 = "0";
            }
            bool eval;
            if (!strcmp(ifArg->A2, "==")) {
                if (isInt(ifArg->A1) && isInt(ifArg->A3)) {
                    int A1Int = strtol(ifArg->A1, NULL, 10);
                    int A3Int = strtol(ifArg->A3, NULL, 10);
                    eval = (A1Int == A3Int);
                } else {
                    eval = !strcmp(ifArg->A1, ifArg->A3);
                }
            } else if (!strcmp(ifArg->A2, "!=")) {
                if (isInt(ifArg->A1) && isInt(ifArg->A3)) {
                    int A1Int = strtol(ifArg->A1, NULL, 10);
                    int A3Int = strtol(ifArg->A3, NULL, 10);
                    eval = (A1Int != A3Int);
                } else {
                    eval = strcmp(ifArg->A1, ifArg->A3);
                }
            } else if (!strcmp(ifArg->A2, "<=")) {
                if (isInt(ifArg->A1) && isInt(ifArg->A3)) {
                    int A1Int = strtol(ifArg->A1, NULL, 10);
                    int A3Int = strtol(ifArg->A3, NULL, 10);
                    eval = (A1Int <= A3Int);
                } else {
                    eval = (strcmp(ifArg->A1, ifArg->A3) <= 0);
                }
            } else if (!strcmp(ifArg->A2, ">=")) {
                if (isInt(ifArg->A1) && isInt(ifArg->A3)) {
                    int A1Int = strtol(ifArg->A1, NULL, 10);
                    int A3Int = strtol(ifArg->A3, NULL, 10);
                    eval = (A1Int >= A3Int);
                } else {
                    eval = (strcmp(ifArg->A1, ifArg->A3) >= 0);
                }
            } else if (!strcmp(ifArg->A2, ">")) {
                if (isInt(ifArg->A1) && isInt(ifArg->A3)) {
                    int A1Int = strtol(ifArg->A1, NULL, 10);
                    int A3Int = strtol(ifArg->A3, NULL, 10);
                    eval = (A1Int > A3Int);
                } else {
                    eval = (strcmp(ifArg->A1, ifArg->A3) > 0);
                }
            } else if (!strcmp(ifArg->A2, "<")) {
                if (isInt(ifArg->A1) && isInt(ifArg->A3)) {
                    int A1Int = strtol(ifArg->A1, NULL, 10);
                    int A3Int = strtol(ifArg->A3, NULL, 10);
                    eval = (A1Int < A3Int);
                } else {
                    eval = (strcmp(ifArg->A1, ifArg->A3) < 0);
                }
            } else {
                //Some log note about no valid operator
                eval = false;
            }
            if (!eval) {
                walker(&i, currentState->script, currentState->scriptSize, currentState->labels, &currentState->labelCount);
            }
            free(tmp);
            free(ifArg);
            break;
        }

        case FI:
            break;

        default:
            //report that something has gone horribly wrong
            break;
    }
    i++;
    currentState->currentScriptPoint = i;
    return outputPause;
}
