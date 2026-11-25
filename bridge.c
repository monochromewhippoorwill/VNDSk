#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include <stdbool.h>
#include "vndskinfo.h"
#include "gtkfuncs.h"
#include "bridge.h"

static int pauseInt = 0;

struct vnState *novelState;

void runScript(bool isTap) {
    int wasTyping = isTyping();
    finishTyping();

    if (pauseInt == 1 && (!isTap || wasTyping)) {
        return;
    }

    pauseInt = 0;

    while (!pauseInt) {
        if (novelState->currentScriptPoint >= novelState->scriptSize) {
            char temp[strlen(novelState->novelPath) + 16];
            snprintf(temp, sizeof(temp), "%sscript/main.scr", novelState->novelPath);
            int newScriptSize = 0;
            struct instructionsList *newScript = scrint(temp, &newScriptSize);
            if (!newScript) {
                fprintf(stderr, "Failed to initialize main jump!\n");
                return;
            }
            cleanInstructionsList(novelState->script, novelState->scriptSize);
            novelState->script = newScript;
            novelState->scriptSize = newScriptSize;
            free(novelState->scriptName);
            novelState->scriptName = strdup("main.scr");
            free(novelState->labels);
            novelState->labels = labelInit(novelState->scriptSize);
            novelState->labelCount = 0;
            novelState->currentScriptPoint = 0;
        }
        pauseInt = executor(novelState);
        if (!isTyping() && pauseInt == 2) {
            pauseInt = 0;
        }
    }
}

void initNovel(const char *pathToNovel) {

    finishTyping();
    //Also free the picture
    gtk_widget_hide(choiceWindow);
    gtk_widget_show(textBox);
    gtk_label_set_text(GTK_LABEL(textLabel), "");


    if (!novelState) {
        novelState = malloc(sizeof(struct vnState));
    } else {
        cleanInstructionsList(novelState->script, novelState->scriptSize);
        free(novelState->scriptName);
        free(novelState->labels);
        cleanVarList(novelState->local);
        cleanVarList(novelState->global);
        free(novelState->novelPath);
        int i = 0;
        while (i < novelState->history->count) {
            free(novelState->history->lines[i]);
            ++i;
        }
        free(novelState->history->lines);
        free(novelState->history);
    }

    if (!novelState) {
        fprintf(stderr, "Failed to initialize novelState, funky RAM stuff.\n");
        return;
    }

    novelState->novelPath = strdup(pathToNovel);
    char temp[strlen(pathToNovel) + 16];
    snprintf(temp, sizeof(temp), "%sscript/main.scr", novelState->novelPath);
    novelState->script = scrint(temp, &novelState->scriptSize);
    novelState->currentScriptPoint = 0;
    novelState->labels = labelInit(novelState->scriptSize);
    novelState->labelCount = 0;
    novelState->local = localTableInit();
    novelState->scriptName = strdup("main.scr");
    //checks to see if save/global.ksav exists
    if (FALSE) {
        //Right now, because we don't have a sav format, it just skips
    } else {
        novelState->global = globalTableInit();
    }
    novelState->history = malloc(sizeof(struct vnHistory));

    if(!novelState->scriptName || !novelState->script || !novelState->labels || !novelState->novelPath || !novelState->local || !novelState->global || !novelState->history) {
        cleanInstructionsList(novelState->script, novelState->scriptSize);
        free(novelState->scriptName);
        free(novelState->labels);
        cleanVarList(novelState->local);
        cleanVarList(novelState->global);
        free(novelState->novelPath);
        free(novelState->history);
        free(novelState);
        novelState = NULL;
        fprintf(stderr, "Failed to initialize novel, funky RAM stuff.\n");
        return;
    }
    //This will have a variable that is defined on startup when a config file is read, but for now it's going to be 1024
    novelState->history->lines = malloc(1024 * sizeof(char *));
    if (!novelState->history->lines) {
        cleanInstructionsList(novelState->script, novelState->scriptSize);
        free(novelState->scriptName);
        free(novelState->labels);
        cleanVarList(novelState->local);
        cleanVarList(novelState->global);
        free(novelState->novelPath);
        free(novelState->history);
        free(novelState);
        novelState = NULL;
        fprintf(stderr, "Failed to initialize novel, funky RAM stuff (after lines).\n");
        return;
    }
    novelState->history->count = 0;
    novelState->history->capacity = 1024;

    //Also check the size of the background images to determine scaling and the height of each box

    //Technically a lie, but it bypasses anything kept from before. Besides, you have to tap *something* to get here, eh?
    runScript(TRUE);
    return;

}
