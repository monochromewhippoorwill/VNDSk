#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <ctype.h>
#include <stdbool.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <glib/gstdio.h>
#include "vndskinfo.h"
#include "gtkfuncs.h"
#include "config.h"
#include "bridge.h"
#include "audio.h"

GtkWidget *pictureImage;

int pauseInt = 0;

struct vnState *novelState;

static void textSizer(int pictureHeight, int pictureWidth, int screenHeight) {
    GtkAllocation alloc;
    gtk_widget_get_allocation(topMenu, &alloc);
    int textHeight = screenHeight - (pictureHeight + alloc.height) - 5;
    if (textHeight < 0) {
        textHeight = 0;
    }
    if (!configTextForcetoImage) {
        gtk_widget_set_size_request(textLabel, largeWidgetSize, textHeight);
        gtk_widget_set_size_request(choiceWindow, largeWidgetSize, textHeight);
    } else {
        gtk_widget_set_size_request(textLabel, pictureWidth, textHeight);
        gtk_widget_set_size_request(choiceWindow, pictureWidth, textHeight);
    }
    return;
}

float imageBox(int baseWidth, int baseHeight) {
    float outputScale;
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
    int screenHeight = gdk_screen_get_height(screen);
    if (!configImageForceLarge) {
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
    } else if (baseWidth) {
        outputScale = (float)largeWidgetSize / baseWidth;
    }

    if (outputScale < 0) {
        int pictureHeight = lroundf(baseHeight / (- outputScale));
        int pictureWidth = lroundf(baseWidth / (- outputScale));
        gtk_widget_set_size_request(pictureBoxTap, pictureWidth, pictureHeight);
        textSizer(pictureHeight, pictureWidth, screenHeight);
    } else {
        int pictureHeight = lroundf(baseHeight * outputScale);
        int pictureWidth = lroundf(baseWidth * outputScale);
        if (!pictureWidth) {
            pictureWidth = largeWidgetSize;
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
        struct stat tempStat;
        fstat(STDERR_FILENO, &tempStat);
        if (tempStat.st_size > 2097152) {
            char *newLogFile = malloc(1048576);
            FILE *oldLog = fopen("/proc/self/fd/2", "r");
            if (!newLogFile || !oldLog) {
                ftruncate(STDERR_FILENO, 0);
                lseek(STDERR_FILENO, 0, SEEK_SET);
            } else {
                fseek(oldLog, -1048576, SEEK_END);
                size_t theBytes = fread(newLogFile, 1, 1048576, oldLog);
                fclose(oldLog);
                ftruncate(STDERR_FILENO, 0);
                lseek(STDERR_FILENO, 0, SEEK_SET);
                fwrite(newLogFile, 1, theBytes, stderr);
                free(newLogFile);
            }
        }
        if (novelState->currentScriptPoint >= novelState->scriptSize) {
            char temp[strlen(novelState->novelPath) + 16];
            snprintf(temp, sizeof(temp), "%sscript/main.scr", novelState->novelPath);
            int newScriptSize = 0;
            char *tempScriptName = strdup("main.scr");
            if (!tempScriptName) {
                fprintf(stderr, "Failed to initialize main!\n");
                return;
            }
            struct instructionsList *newScript = scrint(temp, &newScriptSize);
            if (!newScript) {
                free(tempScriptName);
                fprintf(stderr, "Failed to initialize main jump!\n");
                return;
            }
            struct labelPositions *tempLabels = labelInit(newScriptSize);
            if (!tempLabels) {
                free(tempScriptName);
                cleanInstructionsList(newScript, newScriptSize);
                fprintf(stderr, "Failed to initialize main jump!\n");
                return;
            }
            cleanInstructionsList(novelState->script, novelState->scriptSize);
            novelState->script = newScript;
            novelState->scriptSize = newScriptSize;
            free(novelState->scriptName);
            novelState->scriptName = tempScriptName;
            free(novelState->labels);
            novelState->labels = tempLabels;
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
    musicStopper();
    sfxStopper();

    int i;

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
    char temp[strlen(pathToNovel) + 20];
    snprintf(temp, sizeof(temp), "%sscript/main.scr", pathToNovel);
    novelState->script = scrint(temp, &novelState->scriptSize);
    novelState->currentScriptPoint = 0;
    novelState->labels = labelInit(novelState->scriptSize);
    novelState->labelCount = 0;
    novelState->local = localTableInit();
    novelState->scriptName = strdup("main.scr");
    novelState->global = globalTableInit();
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
    globalLoader(&novelState->global);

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
    int heightTest = 0;
    int widthTest = 0;
    if (background) {
        const gchar *imageTest = g_dir_read_name(background);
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
    }
    if (heightTest <= 0) {
        novelState->currentImage->imageScale = imageBox(0, 0);
        novelState->currentImage->baseWidth = 0;
        novelState->currentImage->baseHeight = 0;
    }
    if (configImageToggledOff) {
        novelState->currentImage->imageScale = imageBox(0, 0);
    }

    if (saveLoadButtonLabels) {
        i = 0;
        while (i < 100) {
            free(saveLoadButtonLabels->labels[i]);
            ++i;
        }
        saveLoadButtonLabels->currentPage = 0;
    } else {
        saveLoadButtonLabels = malloc(sizeof(struct saveLoadButtons));
        if (!saveLoadButtonLabels) {
            free(novelState->currentImage->imageList);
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
        saveLoadButtonLabels->labels = malloc(sizeof(char *) * 100);
        if (!saveLoadButtonLabels->labels) {
            free(saveLoadButtonLabels);
            free(novelState->currentImage->imageList);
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
        saveLoadButtonLabels->currentPage = 0;
    }

    char savePath[strlen(novelState->novelPath) + 6];
    snprintf(savePath, sizeof(savePath), "%ssave/", novelState->novelPath);
    if (g_mkdir(savePath, 0755)) {
        if (errno != EEXIST) {
            perror("Failed to make save directory");
        }
    }

    i = 0;
    while (i < 100) {
        snprintf(temp, sizeof(temp), "%s%d.ksav", savePath, i + 1);
        if (g_file_test(temp, G_FILE_TEST_IS_REGULAR)) {
            FILE *loadFile = fopen(temp, "r");
            if (!loadFile) {
                perror("Either RAM problems, or something's wrong with save/");
                goto backupLabel;
            }
            if (fseek(loadFile, 0, SEEK_END)) {
                perror("Couldn't read save file for some reason");
                fclose(loadFile);
                goto backupLabel;
            }
            long endOffset = ftell(loadFile);
            rewind(loadFile);
            char *loadString = calloc(endOffset + 1, 1);
            if (!loadString) {
                perror("Funky RAM stuff, initializing save file string");
                fclose(loadFile);
                goto backupLabel;
            }
            if (endOffset != fread(loadString, 1, endOffset, loadFile)) {
                perror("Couldn't read save file for some reason");
                fclose(loadFile);
                free(loadString);
                goto backupLabel;
            }
            fclose(loadFile);
            char *saveLabel = saveOuter(loadString, "SAVELABEL = \a{");
            free(loadString);
            if (!saveLabel) {
                perror("Couldn't read save label");
                goto backupLabel;
            }
            saveLoadButtonLabels->labels[i] = saveLabel;
        } else {
            backupLabel:
            saveLoadButtonLabels->labels[i] = strdup("");
        }
        ++i;
    }

    setNewDefaultFont();

    saveLoadButtonPager(saveLoadButtonLabels);

    gtk_widget_set_sensitive(GTK_WIDGET(menuSaveButton), TRUE);
    gtk_widget_set_sensitive(GTK_WIDGET(menuLoadButton), TRUE);
    gtk_widget_set_sensitive(GTK_WIDGET(fileHistoryButton), TRUE);
    gtk_widget_set_sensitive(GTK_WIDGET(menuQuickSaveButton), TRUE);
    gtk_widget_set_sensitive(GTK_WIDGET(menuQuickLoadButton), TRUE);

    //You have to tap *something* to get here, eh?
    runScript(TRUE);
    return;

}

char *saveOuter(char *saveInput, const char *searchString) {
    //Be sure to include the alarm code, i.e. instead of "SCR FILE", do "SCR FILE = \a{", we want as few Bobby Tables as possible
    char *valueLine = strstr(saveInput, searchString);
    if (!valueLine) {
        fprintf(stderr, "Failed to find value \"%s\", malformed save?\n", searchString);
        return NULL;
    }
    char *valueSearch = strchr(valueLine, '{');
    if (!valueSearch) {
        fprintf(stderr, "Failed to find value quantity start, malformed save?\n");
        return NULL;
    }
    int counter = 0;
    int jumper = 0;
    while ("my heart still beats") {
        counter++;
        if (valueSearch[counter] == '{' && valueSearch[counter - 1] == '\a') {
            jumper++;
        }
        if (valueSearch[counter] == '}' && valueSearch[counter + 1] == '\n') {
            if (jumper == 0) {
                break;
            }
            jumper--;
        }
        if (valueSearch[counter] == '\0') {
            fprintf(stderr, "Failed to find value quantity end, malformed save?\n");
            return NULL;
        }
    }
    return strndup(++valueSearch, --counter);
}

void saveLoader(const int saveNum, struct vnState *loadState) {
    size_t pathBuffer = strlen(loadState->novelPath);
    char savePath[pathBuffer + 14];
    if (saveNum) {
        snprintf(savePath, sizeof(savePath), "%ssave/%d.ksav", loadState->novelPath, saveNum);
    } else {
        snprintf(savePath, sizeof(savePath), "%ssave/qck.ksav", loadState->novelPath);
    }

    FILE *loadFile = fopen(savePath, "r");
    if (!loadFile) {
        perror("Either RAM problems, or something's wrong with save/ (shouldn't be able to get there that way, but ynk)");
        return;
    }

    //Copy the file to a string
    if (fseek(loadFile, 0, SEEK_END)) {
        perror("Couldn't read file for some reason");
        fclose(loadFile);
        return;
    }
    long endOffset = ftell(loadFile);
    rewind(loadFile);
    char *loadString = calloc(endOffset + 1, 1);
    if (!loadString) {
        perror("Funky RAM stuff, initializing file string");
        fclose(loadFile);
        return;
    }
    if (endOffset != fread(loadString, 1, endOffset, loadFile)) {
        perror("Couldn't read file for some reason");
        fclose(loadFile);
        free(loadString);
        return;
    }
    fclose(loadFile);

    //Get History from file
    char *loadHistory = saveOuter(loadString, "HISTORY = \a{");
    if (!loadHistory) {
        fprintf(stderr, "Funky RAM Stuff, load History\n");
        free(loadString);
        return;
    }
    char *tempCount = saveOuter(loadHistory, "HISTORY COUNT = \a{");
    if (!tempCount) {
        fprintf(stderr, "Funky RAM Stuff, load History count\n");
        free(loadString);
        free(loadHistory);
        return;
    }
    int loadHistoryCount = abs(strtol(tempCount, NULL, 10));
    free(tempCount);
    char *loadHistoryList = saveOuter(loadHistory, "HISTORY LIST = \a{");
    free(loadHistory);
    if (!loadHistoryList) {
        fprintf(stderr, "Funky RAM Stuff, initializing new History struct\n");
        free(loadString);
        return;
    }
    struct vnHistory *tempHistory = malloc(sizeof(struct vnHistory));
    if (!tempHistory) {
        perror("Funky RAM Stuff, initializing new History struct");
        free(loadString);
        free(loadHistoryList);
        return;
    }
    tempHistory->count = 0;
    tempHistory->capacity = loadState->history->capacity;
    tempHistory->lines = malloc(tempHistory->capacity * sizeof(char *));
    if (!tempHistory->lines) {
        perror("Funky RAM Stuff, initializing new History struct lines");
        free(loadString);
        free(loadHistoryList);
        free(tempHistory);
        return;
    }
    int i = 0;
    while (i < loadHistoryCount) {
        char lineTitle[16];
        snprintf(lineTitle, sizeof(lineTitle), "LINE%04d = \a{", i);
        char *newLine = saveOuter(loadHistoryList, lineTitle);
        if (!newLine) {
            fprintf(stderr, "Funky RAM Stuff, writing new history lines\n");
            free(loadString);
            free(loadHistoryList);
            int ii = 0;
            while (ii < tempHistory->count) {
                free(tempHistory->lines[ii]);
                ++ii;
            }
            free(tempHistory->lines);
            free(tempHistory);
            return;
        }
        addToHistory(newLine, tempHistory);
        free(newLine);
        ++i;
    }
    free(loadHistoryList);

    //Extract the vars
    char *loadLocals = saveOuter(loadString, "LOCAL VARS = \a{");
    if (!loadLocals) {
        fprintf(stderr, "Funky RAM Stuff, grabbing local var info\n");
        free(loadString);
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        return;
    }
    char *tempLocalsCount = saveOuter(loadLocals, "\n\tLOCAL COUNT = \a{");
    if (!tempLocalsCount) {
        fprintf(stderr, "Funky RAM Stuff, grabbing local var count\n");
        free(loadString);
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        free(loadLocals);
        return;
    }
    int loadLocalsCount = abs(strtol(tempLocalsCount, NULL, 10));
    free(tempLocalsCount);
    char *loadLocalsList = saveOuter(loadLocals, "\n\tLOCAL SET = \a{");
    free(loadLocals);
    if (!loadLocalsList) {
        fprintf(stderr, "Funky RAM Stuff, getting local values\n");
        free(loadString);
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        return;
    }
    struct varsTable *tempLocalTable = localTableInit();
    if (!tempLocalTable) {
        fprintf(stderr, "Funky RAM Stuff, initializing new local var table\n");
        free(loadString);
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        free(loadLocalsList);
        return;
    }
    i = 0;
    while (i < loadLocalsCount) {
        char varSaveName[16];
        snprintf(varSaveName, sizeof(varSaveName), "LOCAL%03d = \a{", i);
        char *varName = saveOuter(loadLocalsList, varSaveName);
        if (!varName) {
            fprintf(stderr, "Funky RAM Stuff, setting up new var table\n");
            free(loadString);
            int ii = 0;
            while (ii < tempHistory->count) {
                free(tempHistory->lines[ii]);
                ++ii;
            }
            free(tempHistory->lines);
            free(tempHistory);
            free(loadLocalsList);
            cleanVarList(tempLocalTable);
            return;
        }
        char *varVal = strstr(varName, ", \a");
        if (!varVal) {
            fprintf(stderr, "Bad Var Value in Save, skipping\n");
            free(varName);
            i++;
            continue;
        }
        varVal[0] = '\0';
        varVal += 4;
        varSet(varName, varVal, tempLocalTable);
        free(varName);
        ++i;
    }
    free(loadLocalsList);

    //Extract the Image
    char *loadImage = saveOuter(loadString, "IMAGE INFO = \a{");
    if (!loadImage) {
        fprintf(stderr, "Funky RAM Stuff, getting load image info\n");
        free(loadString);
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        cleanVarList(tempLocalTable);
        return;
    }
    char *imageCountStr = saveOuter(loadImage, "IMAGE COUNT = \a{");
    if (!imageCountStr) {
        fprintf(stderr, "Funky RAM Stuff, getting load image count\n");
        free(loadString);
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        cleanVarList(tempLocalTable);
        free(loadImage);
        return;
    }
    int imageCount = abs(strtol(imageCountStr, NULL, 10));
    free(imageCountStr);
    char *imageCapacityStr = saveOuter(loadImage, "IMAGE CAPACITY = \a{");
    if (!imageCapacityStr) {
        fprintf(stderr, "Funky RAM Stuff, getting load image capacity\n");
        free(loadString);
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        cleanVarList(tempLocalTable);
        free(loadImage);
        return;
    }
    int imageCapacity = abs(strtol(imageCapacityStr, NULL, 10));
    free(imageCapacityStr);
    char *imageSet = saveOuter(loadImage, "IMAGE SET = \a{");
    free(loadImage);
    if (!imageSet) {
        fprintf(stderr, "Funky RAM Stuff, getting load image set\n");
        free(loadString);
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        cleanVarList(tempLocalTable);
        return;
    }
    //Shouldn't happen, but w/e
    if (imageCount > imageCapacity) {
        imageCapacity = imageCount;
    }
    struct rawImage *newImage = malloc(sizeof(struct rawImage) * imageCapacity);
    if (!newImage) {
        fprintf(stderr, "Funky RAM Stuff, initializing new image list\n");
        free(loadString);
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        cleanVarList(tempLocalTable);
        free(imageSet);
        return;
    }
    i = 0;
    while (i < imageCount) {
        if (i == 0) {
            char *isBackground = strstr(imageSet, "BACKGROUND = \a{");
            if (isBackground) {
                char *newBackground = saveOuter(imageSet, "BACKGROUND = \a{");
                if (!newBackground) {
                    fprintf(stderr, "Could not initialize load background, skipping\n");
                    newImage[i].imagePath = NULL;
                    newImage[i].xPos = 0;
                    newImage[i].yPos = 0;
                    i++;
                    continue;
                }
                char *newXPos = strstr(newBackground, ", \a");
                if (!newXPos) {
                    fprintf(stderr, "Could not initialize load background, skipping\n");
                    free(newBackground);
                    newImage[i].imagePath = NULL;
                    newImage[i].xPos = 0;
                    newImage[i].yPos = 0;
                    i++;
                    continue;
                }
                newXPos[0] = '\0';
                newXPos += 3;
                char *newYPos = strchr(newXPos, ',');
                if (!newYPos) {
                    fprintf(stderr, "Could not initialize load background, skipping\n");
                    free(newBackground);
                    newImage[i].imagePath = NULL;
                    newImage[i].xPos = 0;
                    newImage[i].yPos = 0;
                    i++;
                    continue;
                }
                newYPos[0] = '\0';
                newYPos++;
                newImage[i].imagePath = strdup(newBackground);
                if (!newImage[i].imagePath) {
                    fprintf(stderr, "Could not initialize load background, skipping\n");
                    free(newBackground);
                    newImage[i].xPos = 0;
                    newImage[i].yPos = 0;
                    i++;
                    continue;
                }
                newImage[i].xPos = strtol(newXPos, NULL, 10);
                newImage[i].yPos = 0;
                free(newBackground);
            } else {
                newImage[i].imagePath = NULL;
                newImage[i].xPos = 0;
                newImage[i].yPos = 0;
            }
        } else {
            char newSpriteName[16];
            snprintf(newSpriteName, sizeof(newSpriteName), "SPRITE%02d = \a{", i);
            char *newSprite = saveOuter(imageSet, newSpriteName);
            if (!newSprite) {
                fprintf(stderr, "Failed to add sprite number %d\n", i);
                free(loadString);
                int ii = 0;
                while (ii < tempHistory->count) {
                    free(tempHistory->lines[ii]);
                    ++ii;
                }
                free(tempHistory->lines);
                free(tempHistory);
                cleanVarList(tempLocalTable);
                free(imageSet);
                ii = 0;
                while (ii < i) {
                    free(newImage[ii].imagePath);
                    ++ii;
                }
                free(newImage);
                return;
            }
            char *newXPos = strstr(newSprite, ", \a");
            if (!newXPos) {
                fprintf(stderr, "Failed to add sprite number %d\n", i);
                free(loadString);
                int ii = 0;
                while (ii < tempHistory->count) {
                    free(tempHistory->lines[ii]);
                    ++ii;
                }
                free(tempHistory->lines);
                free(tempHistory);
                cleanVarList(tempLocalTable);
                free(imageSet);
                ii = 0;
                while (ii < i) {
                    free(newImage[ii].imagePath);
                    ++ii;
                }
                free(newSprite);
                free(newImage);
                return;
            }
            newXPos[0] = '\0';
            newXPos += 3;
            char *newYPos = strchr(newXPos, ',');
            if (!newYPos) {
                fprintf(stderr, "Failed to add sprite number %d\n", i);
                free(loadString);
                int ii = 0;
                while (ii < tempHistory->count) {
                    free(tempHistory->lines[ii]);
                    ++ii;
                }
                free(tempHistory->lines);
                free(tempHistory);
                cleanVarList(tempLocalTable);
                free(imageSet);
                ii = 0;
                while (ii < i) {
                    free(newImage[ii].imagePath);
                    ++ii;
                }
                free(newSprite);
                free(newImage);
                return;
            }
            newYPos[0] = '\0';
            newYPos++;
            newImage[i].imagePath = strdup(newSprite);
            if (!newImage[i].imagePath) {
                fprintf(stderr, "Failed to add sprite number %d\n", i);
                free(loadString);
                int ii = 0;
                while (ii < tempHistory->count) {
                    free(tempHistory->lines[ii]);
                    ++ii;
                }
                free(tempHistory->lines);
                free(tempHistory);
                cleanVarList(tempLocalTable);
                free(imageSet);
                ii = 0;
                while (ii < i) {
                    free(newImage[ii].imagePath);
                    ++ii;
                }
                free(newSprite);
                free(newImage);
                return;
            }
            newImage[i].xPos = strtol(newXPos, NULL, 10);
            newImage[i].yPos = strtol(newYPos, NULL, 10);
            free(newSprite);
        }
        ++i;
    }
    free(imageSet);

    //Grab Music/SFX

    char *newMusic = saveOuter(loadString, "MUSIC = \a{");
    char *newSFX = saveOuter(loadString, "SFX = \a{");
    int noMusic = 0;
    if (!(newMusic && strlen(newMusic) > 0)) {
        noMusic = 1;
        if (!newMusic) {
            newMusic = strdup("");
        }
    }
    char newMusicBuffer[strlen(newMusic) + 1];
    snprintf(newMusicBuffer, sizeof(newMusicBuffer), "%s", newMusic);
    if (newMusic) {
        free(newMusic);
    }
    int noSFX = 0;
    if (!(newSFX && strlen(newSFX) > 0)) {
        noSFX = 1;
        if (!newSFX) {
            newSFX = strdup("");
        }
    }
    char *repeatValuePointer = strstr(newSFX, ", \a");
    char newSFXBuffer[strlen(newSFX) + 1];
    if (!repeatValuePointer) {
        noSFX = 1;
        goto skipSFX;
    }
    repeatValuePointer[0] = '\0';
    repeatValuePointer += 4;
    long repeatValue = strtol(repeatValuePointer, NULL, 10);
    snprintf(newSFXBuffer, sizeof(newSFXBuffer), "%s", newSFX);
    skipSFX:
    free(newSFX);

    //Grab everything else
    //If an upate changes the way that SCR files are checked, be sure to add a checker.

    char *newScrFile = saveOuter(loadString, "SCR FILE = \a{");
    char *newOffset = saveOuter(loadString, "SCR OFFSET = \a{");
    free(loadString);
    if (!newScrFile || !newOffset) {
        fprintf(stderr, "Failed to set up scr file\n");
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        cleanVarList(tempLocalTable);
        ii = 0;
        while (ii < i) {
            free(newImage[ii].imagePath);
            ++ii;
        }
        free(newImage);
        free(newScrFile);
        if (newOffset) {
            free(newOffset);
        }
        return;
    }
    int newScriptPoint = abs(strtol(newOffset, NULL, 10));
    free(newOffset);


    struct vnState *newState = malloc(sizeof(struct vnState));
    if (!newState) {
        fprintf(stderr, "Failed to set up new state\n");
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        cleanVarList(tempLocalTable);
        ii = 0;
        while (ii < i) {
            free(newImage[ii].imagePath);
            ++ii;
        }
        free(newImage);
        free(newScrFile);
        return;
    }

    newState->scriptName = newScrFile;
    newState->currentScriptPoint = newScriptPoint;
    newState->novelPath = loadState->novelPath;
    newState->global = loadState->global;
    newState->local = tempLocalTable;
    newState->history = tempHistory;

    newState->currentImage = malloc(sizeof(struct fullImage));
    if (!newState->currentImage) {
        fprintf(stderr, "Failed to set up new image\n");
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        cleanVarList(tempLocalTable);
        ii = 0;
        while (ii < i) {
            free(newImage[ii].imagePath);
            ++ii;
        }
        free(newImage);
        free(newScrFile);
        free(newState);
        return;
    }
    newState->currentImage->imageList = newImage;
    newState->currentImage->count = imageCount;
    newState->currentImage->capacity = imageCapacity;
    newState->currentImage->imageScale = loadState->currentImage->imageScale;
    newState->currentImage->baseWidth = loadState->currentImage->baseWidth;
    newState->currentImage->baseHeight = loadState->currentImage->baseHeight;

    char scrPath[strlen(newState->novelPath) + strlen(newState->scriptName) + 8];
    snprintf(scrPath, sizeof scrPath, "%sscript/%s", newState->novelPath, newState->scriptName);
    newState->scriptSize = 0;
    newState->script = scrint(scrPath, &newState->scriptSize);
    if (!newState->script) {
        fprintf(stderr, "Failed to set up new script\n");
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        cleanVarList(tempLocalTable);
        ii = 0;
        while (ii < i) {
            free(newImage[ii].imagePath);
            ++ii;
        }
        free(newImage);
        free(newScrFile);
        free(newState->currentImage);
        free(newState);
        return;
    }
    newState->labels = labelInit(newState->scriptSize);
    if (!newState->labels) {
        fprintf(stderr, "Failed to set up new script\n");
        int ii = 0;
        while (ii < tempHistory->count) {
            free(tempHistory->lines[ii]);
            ++ii;
        }
        free(tempHistory->lines);
        free(tempHistory);
        cleanVarList(tempLocalTable);
        ii = 0;
        while (ii < i) {
            free(newImage[ii].imagePath);
            ++ii;
        }
        cleanInstructionsList(newState->script, newState->scriptSize);
        free(newImage);
        free(newScrFile);
        free(newState->currentImage);
        free(newState);
        return;
    }
    newState->labelCount = 0;
    if (newState->currentScriptPoint > newState->scriptSize) {
        newState->currentScriptPoint = 0;
    }


    //Now that everything is finally done loading, we can finish up. Firsr, clean up the old state.
    finishTyping();

    cleanInstructionsList(loadState->script, loadState->scriptSize);
    free(loadState->scriptName);
    free(loadState->labels);
    cleanVarList(loadState->local);
    int ii = 0;
    while (ii < loadState->history->count) {
        free(loadState->history->lines[ii]);
        ++ii;
    }
    free(loadState->history->lines);
    free(loadState->history);
    resetImage(loadState->currentImage);
    free(loadState->currentImage->imageList);
    free(loadState->currentImage);
    *loadState = *newState;
    free(newState);

    if (!noMusic) {
        playAnMP3(newMusicBuffer);
    } else {
        musicStopper();
    }
    if (!noSFX) {
        if (strlen(newSFXBuffer) < 4) {
            fprintf(stderr, "Improper sound extension\n");
            sfxStopper();
        } else {
            char *extensionChooser = newSFXBuffer + strlen(newSFXBuffer) - 4;
            if (!strcasecmp(extensionChooser, ".aac")) {
                playAnAAC(newSFXBuffer, (int)repeatValue);
            } else if (!strcasecmp(extensionChooser, ".ogg")) {
                playAnOGG(newSFXBuffer, (int)repeatValue);
            } else {
                fprintf(stderr, "Improper sound extension\n");
                sfxStopper();
            }
        }
    } else {
        sfxStopper();
    }

    gtk_widget_hide(choiceWindow);
    gtk_widget_show(textBox);
    showImage(loadState->currentImage);
    if (loadState->history->count > 0) {
        showText(loadState->history);
    }
    if (loadState->currentScriptPoint > 0 && loadState->script[loadState->currentScriptPoint - 1].cmd == CH) {
        loadState->currentScriptPoint--;
        pauseInt = 0;
        runScript(TRUE);
        return;
    } else {
        pauseInt = 1;
    }
    return;
}

void saveMaker(const int saveNum, struct vnState *saveState, const char *saveLabel) {
    //saveNum = 0 -> Quicksave
    //or if saveNum=NULL, I guess, whichever
    size_t pathBuffer = strlen(saveState->novelPath);
    char savePath[pathBuffer + 14];
    char savePathTemp[pathBuffer + 18];

    if (saveNum) {
        snprintf(savePath, sizeof(savePath), "%ssave/%d.ksav", saveState->novelPath, saveNum);
    } else {
        snprintf(savePath, sizeof(savePath), "%ssave/qck.ksav", saveState->novelPath);
    }
    snprintf(savePathTemp, sizeof(savePathTemp), "%s.tmp", savePath);

    FILE *saveFileTemp = fopen(savePathTemp, "w");
    if (!saveFileTemp) {
        perror("RAM problems, or something's wrong with save/");
        return;
    }

    bool goodToGo = TRUE;

    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "SAVELABEL = \a{%s}\n", saveLabel)));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "VNDSK VERSION = \a{%f}\n", VERSION_NUMBER)));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "SCR FILE = \a{%s}\n", saveState->scriptName)));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "SCR OFFSET = \a{%d}\n", saveState->currentScriptPoint)));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "IMAGE INFO = \a{\n")));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tIMAGE COUNT = \a{%d}\n", saveState->currentImage->count)));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tIMAGE CAPACITY = \a{%d}\n", saveState->currentImage->capacity)));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tIMAGE SET = \a{\n")));
    int i = 0;
    while (i < saveState->currentImage->count) {
        if (!i) {
            if (saveState->currentImage->imageList[i].imagePath) {
                goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\t\tBACKGROUND = \a{%s, \a%d, 0}\n", saveState->currentImage->imageList[i].imagePath, saveState->currentImage->imageList[i].xPos)));
            }
        } else {
            goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\t\tSPRITE%02d = \a{%s, \a%d, %d}\n", i, saveState->currentImage->imageList[i].imagePath, saveState->currentImage->imageList[i].xPos, saveState->currentImage->imageList[i].yPos)));
        }
        ++i;
    }
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\t}\n}\n")));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "LOCAL VARS = \a{\n")));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tLOCAL COUNT = \a{%d}\n", saveState->local->count)));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tLOCAL SET = \a{\n")));
    i = 0;
    while (i < saveState->local->count) {
        goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\t\tLOCAL%03d = \a{%s, \a %s}\n", i, saveState->local->contents[i].var, saveState->local->contents[i].val)));
        ++i;
    }
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\t}\n}\n")));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "HISTORY = \a{\n")));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tHISTORY COUNT = \a{%d}\n", saveState->history->count)));
    // (Capacity is in Config, not the save)
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tHISTORY LIST = \a{\n")));
    i = 0;
    while (i < saveState->history->count) {
        goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\t\tLINE%04d = \a{%s}\n", i, saveState->history->lines[i])));
        ++i;
    }
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\t}\n}\n")));

    struct saveMusicOut saveMusic = musicSaveInfo();
    if (saveMusic.musicSaveName) {
        goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tMUSIC = \a{%s}\n", saveMusic.musicSaveName)));
    } else {
        goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tMUSIC = \a{}\n")));
    }
    if (saveMusic.sfxSaveName && saveMusic.saveRepeat) {
        goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tSFX = \a{%s, \a %d}\n", saveMusic.sfxSaveName, saveMusic.saveRepeat)));
    } else {
        goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tSFX = \a{}\n")));
    }
    goodToGo = (!(fclose(saveFileTemp)) && goodToGo);


    if (goodToGo) {
        remove(savePath);
        rename(savePathTemp, savePath);
    } else {
        remove(savePathTemp);
    }
    return;
}

void globalLoader(struct varsTable **global) {
    size_t pathBuffer = strlen(novelState->novelPath);
    char savePath[pathBuffer + 17];
    snprintf(savePath, sizeof(savePath), "%ssave/global.ksav", novelState->novelPath);

    FILE *loadFile = fopen(savePath, "r");
    if (!loadFile) {
        if (!(errno == ENOENT)) {
            perror("RAM problems loading Global file");
        }
        return;
    }

    if (fseek(loadFile, 0, SEEK_END)) {
        perror("Couldn't read file for some reason");
        fclose(loadFile);
        return;
    }
    long endOffset = ftell(loadFile);
    rewind(loadFile);
    char *loadString = calloc(endOffset + 1, 1);
    if (!loadString) {
        perror("Funky RAM stuff, initializing file string");
        fclose(loadFile);
        return;
    }
    if (endOffset != fread(loadString, 1, endOffset, loadFile)) {
        perror("Couldn't read file for some reason");
        fclose(loadFile);
        free(loadString);
        return;
    }
    fclose(loadFile);

    char *loadGlobals = saveOuter(loadString, "GLOBAL VARS = \a{");
    if (!loadGlobals) {
        fprintf(stderr, "Funky RAM Stuff, grabbing global var info\n");
        free(loadString);
        return;
    }
    char *tempGlobalsCount = saveOuter(loadGlobals, "\n\tGLOBAL COUNT = \a{");
    if (!tempGlobalsCount) {
        fprintf(stderr, "Funky RAM Stuff, grabbing global var count\n");
        free(loadString);
        free(loadGlobals);
        return;
    }
    int loadGlobalsCount = abs(strtol(tempGlobalsCount, NULL, 10));
    free(tempGlobalsCount);
    char *loadGlobalsList = saveOuter(loadGlobals, "\n\tGLOBAL SET = \a{");
    free(loadGlobals);
    if (!loadGlobalsList) {
        fprintf(stderr, "Funky RAM Stuff, getting global values\n");
        free(loadString);
        return;
    }
    struct varsTable *tempGlobalTable = globalTableInit();
    if (!tempGlobalTable) {
        fprintf(stderr, "Funky RAM Stuff, initializing new global var table\n");
        free(loadString);
        free(loadGlobalsList);
        return;
    }
    int i = 0;
    while (i < loadGlobalsCount) {
        char varSaveName[16];
        snprintf(varSaveName, sizeof(varSaveName), "GLOBAL%03d = \a{", i);
        char *varName = saveOuter(loadGlobalsList, varSaveName);
        if (!varName) {
            fprintf(stderr, "Funky RAM Stuff, setting up new var table\n");
            free(loadString);
            free(loadGlobalsList);
            cleanVarList(tempGlobalTable);
            return;
        }
        char *varVal = strstr(varName, ", \a");
        if (!varVal) {
            fprintf(stderr, "Bad Var Value in Save, skipping\n");
            free(varName);
            i++;
            continue;
        }
        varVal[0] = '\0';
        varVal += 4;
        varSet(varName, varVal, tempGlobalTable);
        free(varName);
        ++i;
    }
    free(loadGlobalsList);
    free(loadString);

    cleanVarList(*global);
    *global = tempGlobalTable;

    return;
}

void globalSaver(const struct varsTable *global) {

    size_t pathBuffer = strlen(novelState->novelPath);
    char savePath[pathBuffer + 17];
    char savePathTemp[pathBuffer + 21];

    snprintf(savePath, sizeof(savePath), "%ssave/global.ksav", novelState->novelPath);
    snprintf(savePathTemp, sizeof(savePathTemp), "%s.tmp", savePath);

    FILE *saveFileTemp = fopen(savePathTemp, "w");
    if (!saveFileTemp) {
        perror("Either some RAM problems, or something's wrong with save/");
        return;
    }

    bool goodToGo = TRUE;

    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "VNDSK VERSION = \a{%f}\n", VERSION_NUMBER)));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "GLOBAL VARS = \a{\n")));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tGLOBAL COUNT = \a{%d}\n", global->count)));
    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\tGLOBAL SET = \a{\n")));
    int i = 0;
    while (i < global->count) {
        goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\t\tGLOBAL%03d = \a{%s, \a %s}\n", i, global->contents[i].var, global->contents[i].val)));
        ++i;
    }

    goodToGo = (goodToGo && (-1 < fprintf(saveFileTemp, "\t}\n}\n")));

    goodToGo = (!(fclose(saveFileTemp)) && goodToGo);

    if (goodToGo) {
        remove(savePath);
        rename(savePathTemp, savePath);
    } else {
        remove(savePathTemp);
    }
    return;
}
