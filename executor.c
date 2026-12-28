#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include <stdbool.h>
#include "vndskinfo.h"
#include "gtkfuncs.h"
#include "bridge.h"
#include "audio.h"

struct splitArg {
    char *A1;
    char *A2;
    char *A3;
};

struct splitArg *copyArg(const char *arg, const struct varsTable *localTable, const struct varsTable *globalTable) {
    size_t arglen = strlen(arg);
    char newArg[MAX_LINE * 4];
    struct splitArg *OutArg = malloc(sizeof(struct splitArg));
    if (!OutArg) {
        return NULL;
    }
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
    if (!OutArg->A1) {
        free(OutArg);
        return NULL;
    }
    OutArg->A2 = OutArg->A1 + strlen(newArg);
    OutArg->A3 = OutArg->A1 + strlen(newArg);
    return OutArg;
}

// This part takes an argument (in the form of a splitArg with A2 and A3 pointing to the terminator of A1, probably from the previous function) and splits it into 1-3 parts
// It is ONLY to be used on commands that need it, found on the wiki.

void splitArgIntoTwoOrThree(struct splitArg *arg) {
    char *space;
    if (arg->A1[0] == '\"') { // Probably pointless, as I don't think any function that would call this can open with a string.
        char *stringJIC = strchr(arg->A1 + 1, '\"');
        if (!stringJIC) {
            space = strpbrk(arg->A1, " \t");
        } else {
            space = strpbrk(stringJIC, " \t");
        }
    } else {
        space = strpbrk(arg->A1, " \t");
    }
    if (space) {
        *space = '\0';
        arg->A2 = space + 1;
        while (arg->A2[0] == ' ' || arg->A2[0] == '\t') {
            ++arg->A2;
        }
        space = strpbrk(arg->A2, " \t");
        if (space) {
            *space = '\0';
            arg->A3 = space + 1;
            while (arg->A3[0] == ' ' || arg->A3[0] == '\t') {
                ++arg->A3;
            }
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
        i = 0;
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

void addToHistory(const char *line, struct vnHistory *history) {
    if (history->count == history->capacity) {
        free(history->lines[0]);
        memmove(&history->lines[0], &history->lines[1], (history->capacity - 1) * sizeof(char *));
        history->count -= 1;
    }
    history->lines[history->count] = strdup(line);
    if (!history->lines[history->count]) {
        perror("Funky RAM Stuff, add to History");
        return;
    }
    history->count += 1;
}

void resetImage(struct fullImage *oldImage) {
    int i = 0;
    while (i < oldImage->count) {
        free(oldImage->imageList[i].imagePath);
        ++i;
    }
    oldImage->count = 0;
    return;
}

int executor(struct vnState *currentState) {
    int outputPause = 0;
    int i = currentState->currentScriptPoint;
    switch (currentState->script[i].cmd) {
        case BG: {
            //load BG Image
            struct splitArg *bgArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            if (!bgArg) {
                perror("Funky RAM Stuff, Checking BG args");
                break;
            }
            splitArgIntoTwoOrThree(bgArg);
            resetImage(currentState->currentImage);
            size_t imageBuffer = strlen(bgArg->A1);
            size_t novelBuffer = strlen(currentState->novelPath);
            char imagePath[novelBuffer + 11 + imageBuffer + 1];
            snprintf(imagePath, sizeof(imagePath), "%sbackground/%s", currentState->novelPath, bgArg->A1);
            currentState->currentImage->imageList[0].imagePath = strdup(imagePath);
            if (!currentState->currentImage->imageList[0].imagePath) {
                perror("Funky RAM Stuff, Changing BG path");
                free(bgArg->A1);
                free(bgArg);
                break;
            }
            if (!strcmp(bgArg->A2, "")) {
                fprintf(stderr,"Background Image %sbackground/%s with %s frames\n", currentState->novelPath, bgArg->A1, "16");
                currentState->currentImage->imageList[0].xPos = 16;
            } else {
                fprintf(stderr, "Background Image %sbackground/%s with %s frames\n", currentState->novelPath, bgArg->A1, bgArg->A2);
                currentState->currentImage->imageList[0].xPos = strtol(bgArg->A2, NULL, 10);
            }
            currentState->currentImage->imageList[0].yPos = 0;
            currentState->currentImage->count = 1;
            showImage(currentState->currentImage);
            free(bgArg->A1);
            free(bgArg);
            break;
        }

        case SI: {
            //Put an image in the foreground
            struct splitArg *siArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            if (!siArg) {
                perror("Funky RAM Stuff, Checking SI args");
                break;
            }
            splitArgIntoTwoOrThree(siArg);
            if (currentState->currentImage->count == 0) {
                currentState->currentImage->imageList[0].imagePath = NULL;
                currentState->currentImage->count = 1;
            } else if (currentState->currentImage->count == currentState->currentImage->capacity) {
                int newCapacity = currentState->currentImage->capacity * 2;
                struct rawImage *tempImage = realloc(currentState->currentImage->imageList, sizeof(struct rawImage) * newCapacity);
                if (!tempImage) {
                    perror("Funky RAM Stuff, Adding more sprite capacity");
                    free(siArg->A1);
                    free(siArg);
                    break;
                }
                currentState->currentImage->imageList = tempImage;
                currentState->currentImage->capacity = newCapacity;
            }
            size_t imageBuffer = strlen(siArg->A1);
            size_t novelBuffer = strlen(currentState->novelPath);
            char imagePath[novelBuffer + 11 + imageBuffer + 1];
            snprintf(imagePath, sizeof(imagePath), "%sforeground/%s", currentState->novelPath, siArg->A1);
            currentState->currentImage->imageList[currentState->currentImage->count].imagePath = strdup(imagePath);
            if (!currentState->currentImage->imageList[currentState->currentImage->count].imagePath) {
                perror("Funky RAM Stuff, changing sprite path");
                free(siArg->A1);
                free(siArg);
                break;
            }
            currentState->currentImage->imageList[currentState->currentImage->count].xPos = strtol(siArg->A2, NULL, 10);
            currentState->currentImage->imageList[currentState->currentImage->count].yPos = strtol(siArg->A3, NULL, 10);
            currentState->currentImage->count++;
            fprintf(stderr, "Foreground Image %sforeground/%s at x=%s and y=%s\n", currentState->novelPath, siArg->A1, siArg->A2, siArg->A3);
            showImage(currentState->currentImage);
            free(siArg->A1);
            free(siArg);
            break;
        }

        case SO: {
            //Play a sound (Will probably not do anything for a while, currently debug text)
            struct splitArg *soArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            if (!soArg) {
                perror("Funky RAM Stuff, Checking SO args");
                break;
            }
            splitArgIntoTwoOrThree(soArg);
            if (!strcmp(soArg->A1, "~")) {
               fprintf(stderr, "Stop sound\n");
               sfxStopper();
            } else {
                if (!holdID) {
                    if (strlen(soArg->A1) < 4) {
                        fprintf(stderr, "Improper sound name\n");
                        free(soArg->A1);
                        free(soArg);
                        break;
                    }
                    char *extensionChooser = soArg->A1 + strlen(soArg->A1) - 4;
                    if (!strcasecmp(extensionChooser, ".aac")) {
                        playAnAAC(soArg->A1, (int)strtol(soArg->A2, NULL, 10));
                    } else if (!strcasecmp(extensionChooser, ".ogg")) {
                        playAnOGG(soArg->A1, (int)strtol(soArg->A2, NULL, 10));
                    } else {
                        fprintf(stderr, "Improper sound extension\n");
                        free(soArg->A1);
                        free(soArg);
                        break;
                    }
                    fprintf(stderr, "Playing sound file %ssound/%s %s times\n", currentState->novelPath, soArg->A1, soArg->A2);
                } else {
                    sfxStopper();
                }
            }
            free(soArg->A1);
            free(soArg);
            break;
        }

        case MU: {
            //Play some music (Will probably not do anything for a while, currently debug text)
            struct splitArg *muArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            if (!muArg) {
                perror("Funky RAM Stuff, Checking MU args");
                break;
            }
            if (!strcmp(muArg->A1, "~")) {
               fprintf(stderr, "Stop music\n");
               musicStopper();
            } else {
               fprintf(stderr, "Playing music file %ssound/%s\n", currentState->novelPath, muArg->A1);
               playAnMP3(muArg->A1);
            }
            free(muArg->A1);
            free(muArg);
            break;
        }

        case TE: {
            struct splitArg *text = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            if (!text) {
                perror("Funky RAM Stuff, Checking TE args");
                break;
            }
            if (currentState->script[i].match == -1 || currentState->script[i].match == -3) {
                outputPause = 1;
            } else {
                outputPause = 2;
            }
            if (currentState->script[i].match == -3 || currentState->script[i].match == -4) {
                addToHistory("", currentState->history);
                showText(currentState->history);
            } else {
                addToHistory(text->A1, currentState->history);
                showText(currentState->history);
            }
            free(text->A1);
            free(text);
            break;
        }

        case CH: {

            struct splitArg *chArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);

            if (!chArg) {
                perror("Funky RAM Stuff, Checking CH args");
                break;
            }

            outputPause = 3;
            int choices = 1;
            char *searcher = strchr(chArg->A1, '|');
            while(searcher != NULL) {
                searcher++;
                searcher = strchr(searcher, '|');
                choices++;
            }
            char *choicePoints[choices];
            int ii = 0;
            choicePoints[ii] = chArg->A1;
            searcher = strchr(chArg->A1, '|');
            while(searcher != NULL) {
                ii++;
                searcher[0] = '\0';
                searcher++;
                choicePoints[ii] = searcher;
                searcher = strchr(searcher, '|');
            }

            struct vnHistory choiceList;
            choiceList.lines = choicePoints;
            choiceList.count = choices;
            choiceList.capacity = choices;

            showChoices(&choiceList);

            free(chArg->A1);
            free(chArg);
            break;
        }

        case SV: {
            struct splitArg *svArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            if (!svArg) {
                perror("Funky RAM Stuff, Checking SV args");
                break;
            }
            splitArgIntoTwoOrThree(svArg);
            if (!strcmp(svArg->A1, "~") && !strcmp(svArg->A2, "~")) {
                free(svArg->A1);
                free(svArg);
                struct varsTable *tempLocal = localTableInit();
                if (!tempLocal) {
                    perror("Funky RAM Stuff, cleaning old Local table");
                    break;
                }
                cleanVarList(currentState->local);
                currentState->local = tempLocal;
                break;
            }
            if (svArg->A2[0] == '=') {
                char *cur3;
                if (svArg->A3[0] != '"' && !isInt(svArg->A3)) {
                    cur3 = varLookup(svArg->A3, currentState->local);
                    if (!cur3) {
                        cur3 = varLookup(svArg->A3, currentState->global);
                    }
                    if(!cur3) {
                        cur3 = "0";
                    }
                } else {
                    cur3 = svArg->A3;
                }
                varSet(svArg->A1, cur3, currentState->local);
            } else if (svArg->A2[0] == '+') {
                char *cur3;
                if (svArg->A3[0] != '"' && !isInt(svArg->A3)) {
                    cur3 = varLookup(svArg->A3, currentState->local);
                    if (!cur3) {
                        cur3 = varLookup(svArg->A3, currentState->global);
                    }
                    if(!cur3) {
                        cur3 = "0";
                    }
                } else {
                    cur3 = svArg->A3;
                }
                varAdd(svArg->A1, cur3, currentState->local);
            } else if (svArg->A2[0] == '-') {
                char *cur = varLookup(svArg->A1, currentState->local);
                if(!cur) {
                    cur = "0";
                }
                char *cur3;
                if (svArg->A3[0] != '"' && !isInt(svArg->A3)) {
                    cur3 = varLookup(svArg->A3, currentState->local);
                    if (!cur3) {
                        cur3 = varLookup(svArg->A3, currentState->global);
                    }
                    if(!cur3) {
                        cur3 = "0";
                    }
                } else {
                    cur3 = svArg->A3;
                }
                if (!isInt(cur) || !isInt(cur3)) {
                    fprintf(stderr, "Can't subtract from a str, sorry.\n");
                } else {
                    int subtractA3Int = strtol(cur3, NULL, 10);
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
            if (!svArg) {
                perror("Funky RAM Stuff, Checking GV args");
                break;
            }
            splitArgIntoTwoOrThree(svArg);
            if (!strcmp(svArg->A1, "~") && !strcmp(svArg->A2, "~")) {
                free(svArg->A1);
                free(svArg);
                struct varsTable *tempGlobal = globalTableInit();
                if (!tempGlobal) {
                    perror("Funky RAM Stuff, cleaning old Global table");
                    break;
                }
                cleanVarList(currentState->global);
                currentState->global = tempGlobal;
                globalSaver(currentState->global);
                break;
            }
            char *tempArg = svArg->A3;
            if (svArg->A3[0] != '"' && !isInt(svArg->A3)) {
                tempArg = varLookup(svArg->A3, currentState->local);
                if (!tempArg) {
                    tempArg = varLookup(svArg->A3, currentState->global);
                    if (!tempArg) {
                        tempArg = "0";
                    }
                }
            }
            if (svArg->A2[0] == '=') {
                varSet(svArg->A1, tempArg, currentState->global);
            } else if (svArg->A2[0] == '+') {
                varAdd(svArg->A1, tempArg, currentState->global);
            } else if (svArg->A2[0] == '-') {
                char *cur = varLookup(svArg->A1, currentState->global);
                if(!cur) {
                    cur = "0";
                }
                if (!isInt(cur) || !isInt(tempArg)) {
                    fprintf(stderr, "Can't subtract from a str, sorry.\n");
                } else {
                    int subtractA3Int = strtol(tempArg, NULL, 10);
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
            globalSaver(currentState->global);
            free(svArg->A1);
            free(svArg);
            break;
        }

        case JP: {
            struct splitArg *jpArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            if (!jpArg) {
                perror("Funky RAM Stuff, Checking JP args");
                break;
            }
            splitArgIntoTwoOrThree(jpArg);
            char scrPath[strlen(currentState->novelPath) + strlen(jpArg->A1) + 8];
            snprintf(scrPath, sizeof scrPath, "%sscript/%s", currentState->novelPath, jpArg->A1);
            int newScriptSize = 0;
            char *tempScriptName = strdup(jpArg->A1);
            if (!tempScriptName) {
                fprintf(stderr, "Failed to initialize jump name!\n");
                free(jpArg->A1);
                free(jpArg);
                break;
            }
            struct instructionsList *newScript = scrint(scrPath, &newScriptSize);
            if (!newScript) {
                fprintf(stderr, "Failed to initialize jump script!\n");
                char breakTheBadNews[21 + strlen(jpArg->A1) + 1];
                snprintf(breakTheBadNews, sizeof(breakTheBadNews), "Couldn't open script %s", jpArg->A1);
                addToHistory(breakTheBadNews, currentState->history);
                showText(currentState->history);
                outputPause = 1;
                free(tempScriptName);
                free(jpArg->A1);
                free(jpArg);
                break;
            }
            struct labelPositions *tempLabels = labelInit(newScriptSize);
            if (!tempLabels) {
                fprintf(stderr, "Failed to initialize jump script!\n");
                cleanInstructionsList(newScript, newScriptSize);
                free(tempScriptName);
                free(jpArg->A1);
                free(jpArg);
                break;
            }
            currentState->currentScriptPoint = -1;
            if (strlen(jpArg->A2) > 0) {
                int i = 0;
                int found = 0;
                int foundOffset = 0;
                while (i < newScriptSize) {
                    if (newScript[i].cmd == LB && !strcmp(newScript[i].arg, jpArg->A2)) {
                        found = 1;
                        foundOffset = i;
                        break;
                    }
                    ++i;
                }
                if (found) {
                    currentState->currentScriptPoint = foundOffset - 1;
                } else {
                    fprintf(stderr, "Jump goto arg not found, ignoring.\n");
                }
            }
            cleanInstructionsList(currentState->script, currentState->scriptSize);
            currentState->script = newScript;
            currentState->scriptSize = newScriptSize;
            free(currentState->scriptName);
            i = currentState->currentScriptPoint;
            currentState->scriptName = tempScriptName;
            free(currentState->labels);
            currentState->labels = tempLabels;
            currentState->labelCount = 0;
            fprintf(stderr, "Jumped to file: %s\n", tempScriptName);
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
            if (!randArg) {
                perror("Funky RAM Stuff, Checking RD args");
                break;
            }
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
            if (globCheck && !varLookup(randArg->A1, currentState->local)) {
                varSet(randArg->A1, newVal, currentState->global);
                globalSaver(currentState->global);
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

        case GT: { //goto
            //In the case that the GOTO is a $
            if (strchr(currentState->script[i].arg, '$')) {
                struct splitArg *gtArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
                bool gtg = TRUE;
                if (!gtArg) {
                    perror("Couldn't set variable arg, attempting literal");
                    gtg = FALSE;
                }
                if (gtg && strlen(gtArg->A1) > 0) {
                    int j = 0;
                    int found = 0;
                    int foundOffset = 0;
                    while (j < currentState->scriptSize) {
                        if (currentState->script[j].cmd == LB && !strcmp(currentState->script[j].arg, gtArg->A1)) {
                            found = 1;
                            foundOffset = j;
                            break;
                        }
                        ++j;
                    }
                    if (found) {
                        i = foundOffset - 1;
                        free(gtArg->A1);
                        free(gtArg);
                        break;
                    } else {
                        fprintf(stderr, "Goto variable arg not found, attempting literal.\n");
                    }
                }
                if (gtg) {
                    free(gtArg->A1);
                    free(gtArg);
                }
            }

            walker(&i, currentState->script, currentState->scriptSize, currentState->labels, &currentState->labelCount);
            break;
        }

        case CT:
            //Shouldn't ever happen, but JIC.
            finishTyping();

            addToHistory("\a", currentState->history);
            gtk_label_set_text(GTK_LABEL(textLabel), "");

            break;

        case FCT:
            //Shouldn't ever happen, but JIC.
            finishTyping();

            int ii = 0;
            while (ii < currentState->history->count) {
                free(currentState->history->lines[ii]);
                ++ii;
            }
            currentState->history->count = 0;
            gtk_label_set_text(GTK_LABEL(textLabel), "");

            break;

        case IF: {
            char *tmp;
            struct splitArg *ifArg = copyArg(currentState->script[i].arg, currentState->local, currentState->global);
            if (!ifArg) {
                perror("Funky RAM Stuff, Checking IF args");
                break;
            }
            splitArgIntoTwoOrThree(ifArg);
            tmp = ifArg->A1;
            char *newA3 = varLookup(ifArg->A3, currentState->local);
            if (!newA3) {
                newA3 = varLookup(ifArg->A3, currentState->global);
            }
            if (newA3) {
                ifArg->A3 = newA3;
            } else if (strlen(ifArg->A3) >= 2 && ifArg->A3[0] == '\"' && ifArg->A3[strlen(ifArg->A3) - 1] == '\"') {
                ifArg->A3[strlen(ifArg->A3) - 1] = '\0';
                ifArg->A3++;
            } else if (!isInt(ifArg->A3)) {
                ifArg->A3 = "0";
            }
            char *newA1 = varLookup(ifArg->A1, currentState->local);
            if (!newA1) {
                newA1 = varLookup(ifArg->A1, currentState->global);
            }
            if (newA1) {
                ifArg->A1 = newA1;
            }
            if (!newA1 && !isInt(ifArg->A1)) {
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
