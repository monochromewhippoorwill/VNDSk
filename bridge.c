#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include <stdbool.h>
#include "vndskinfo.h"
#include "gtkfuncs.h"
#include "bridge.h"

GtkWidget *pictureImage;

static int pauseInt = 0;

struct vnState *novelState;

static void textSizer(int pictureHeight, int pictureWidth, int screenHeight) {
    GtkAllocation alloc;
    gtk_widget_get_allocation(topMenu, &alloc);
    int textHeight = screenHeight - (pictureHeight + alloc.height);
    gtk_widget_set_size_request(textLabel, pictureWidth, textHeight);
    gtk_widget_set_size_request(choiceWindow, pictureWidth, textHeight);
    return;
}

int imageBox(int baseWidth, int baseHeight) {
    int outputScale;
    if (!baseHeight && !baseWidth) {
        outputScale = 0;
    } else {
        outputScale = 1;
    }
    GdkScreen *screen = gdk_screen_get_default();
    if (!screen) {
        fprintf(stderr, "Do you guys not have screens?\n");
        return 0;
    }
    int screenWidth = gdk_screen_get_width(screen);
    int screenHeight = gdk_screen_get_height(screen);
    int maxHeight = screenHeight / 2;
    int testWidth = baseWidth;
    if (baseHeight < maxHeight && baseHeight) {
        int weightWatcher = 1;
        while ("my guitar gently weeps") {
            if ((baseHeight * (weightWatcher + 1)) > maxHeight) {
                break;
            }
            weightWatcher++;
        }
        outputScale = weightWatcher;
        testWidth = baseWidth * outputScale;
    } else if (baseHeight > maxHeight) {
        int weightWatcher = 2;
        while ("you see a chance") {
            if ((baseHeight / weightWatcher) <= maxHeight) {
                break;
            }
            weightWatcher++;
        }
        outputScale = - weightWatcher;
        testWidth = baseWidth / weightWatcher;
    }

    if (testWidth > screenWidth) {
        int weightWatcher = outputScale;
        while ("the city sleeps") {
            if (weightWatcher < 0) {
                if ((baseWidth / (- weightWatcher)) <= screenWidth) {
                    break;
                }
            } else if (weightWatcher > 0) {
                if ((baseWidth * weightWatcher) <= screenWidth) {
                    break;
                }
            }
            weightWatcher--;
        }
        outputScale = weightWatcher;
    }

    if (outputScale < 0) {
        int pictureHeight = baseHeight / (- outputScale);
        int pictureWidth = baseWidth / (- outputScale);
        gtk_widget_set_size_request(pictureBoxTap, pictureWidth, pictureHeight);
        textSizer(pictureHeight, pictureWidth, screenHeight);
    } else {
        int pictureHeight = baseHeight * outputScale;
        int pictureWidth = baseWidth * outputScale;
        if (!pictureWidth) {
            pictureWidth = screenWidth - 20;
        }
        gtk_widget_set_size_request(pictureBoxTap, pictureWidth, pictureHeight);
        textSizer(pictureHeight, pictureWidth, screenHeight);
    }

    return outputScale;
}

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

    gtk_widget_hide(choiceWindow);
    gtk_widget_show(textBox);
    gtk_label_set_text(GTK_LABEL(textLabel), "");

    if (pictureImage) {
        gtk_widget_destroy(pictureImage);
    }
    pictureImage = gtk_image_new();
    gtk_fixed_put(GTK_FIXED(pictureBox), pictureImage, 0, 0);
    gtk_widget_show(pictureImage);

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
        resetImage(novelState->currentImage);
        free(novelState->currentImage->imageList);
        free(novelState->currentImage);
    }

    if (!novelState) {
        fprintf(stderr, "Failed to initialize novelState, funky RAM stuff or no valid novel.\n");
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
        free(novelState->history->lines);
        free(novelState->history);
        free(novelState);
        novelState = NULL;
        fprintf(stderr, "Failed to initialize novel, funky RAM stuff (after lines).\n");
        return;
    }
    novelState->history->count = 0;
    novelState->history->capacity = 1024;

    novelState->currentImage = malloc(sizeof(struct fullImage));

    if (!novelState->currentImage) {
        cleanInstructionsList(novelState->script, novelState->scriptSize);
        free(novelState->scriptName);
        free(novelState->labels);
        cleanVarList(novelState->local);
        cleanVarList(novelState->global);
        free(novelState->novelPath);
        free(novelState->history->lines);
        free(novelState->history);
        free(novelState);
        novelState = NULL;
        fprintf(stderr, "Failed to initialize novel, funky RAM stuff initializing image.\n");
        return;
    }

    novelState->currentImage->imageList = malloc(sizeof(struct rawImage) * 16);

    if (!novelState->currentImage->imageList) {
        cleanInstructionsList(novelState->script, novelState->scriptSize);
        free(novelState->scriptName);
        free(novelState->labels);
        cleanVarList(novelState->local);
        cleanVarList(novelState->global);
        free(novelState->novelPath);
        free(novelState->history->lines);
        free(novelState->history);
        free(novelState->currentImage);
        free(novelState);
        novelState = NULL;
        fprintf(stderr, "Failed to initialize novel, funky RAM stuff initializing image.\n");
        return;
    }

    novelState->currentImage->capacity = 16;
    novelState->currentImage->count = 0;

    //Also check the size of the background images to determine scaling and the height of each box

    snprintf(temp, sizeof(temp), "%sbackground/", novelState->novelPath);
    size_t backgroundBuffer = strlen(temp);
    GDir *background = g_dir_open(temp, 0, NULL);
    const gchar *imageTest = g_dir_read_name(background);
    int heightTest = 0;
    int widthTest = 0;
    while (imageTest) {
        char temptemp[backgroundBuffer + strlen(imageTest) + 1];
        snprintf(temptemp, sizeof(temptemp), "%sbackground/%s", novelState->novelPath, imageTest);
        GdkPixbufFormat *imageNotes = gdk_pixbuf_get_file_info(temptemp, &widthTest, &heightTest);
        if(imageNotes && widthTest) {
            //Max height = half screen size
            // If the scale is fractional, report as a negative int (inverse of fraction)
            novelState->currentImage->baseWidth = widthTest;
            novelState->currentImage->baseHeight = heightTest;
            novelState->currentImage->imageScale = imageBox(widthTest, heightTest);
            break;
        } else {
            imageTest = g_dir_read_name(background);
        }
    }
    g_dir_close(background);
    if (heightTest <= 0) {
        novelState->currentImage->imageScale = imageBox(0, 0);
        novelState->currentImage->baseWidth = 0;
        novelState->currentImage->baseHeight = 0;
    }


    //You have to tap *something* to get here, eh?
    runScript(TRUE);
    return;

}
