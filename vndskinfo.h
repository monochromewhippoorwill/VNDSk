#ifndef VNDSKINFO_H
#define VNDSKINFO_H

#include "scrinfo.h"
#include "var.h"

#define VERSION_NUMBER 0.3

struct rawImage {
    char *imagePath;
    int xPos;
    int yPos;
};

struct fullImage {
    struct rawImage *imageList;
    int count;
    int capacity;
    float imageScale;
    int baseWidth;
    int baseHeight;
};

struct vnHistory {
    char **lines;
    int count;
    int capacity;
};

struct vnState {
    struct instructionsList *script;
    int scriptSize;
    int currentScriptPoint;
    char *scriptName;
    struct labelPositions *labels;
    int labelCount;
    struct varsTable *local;
    struct varsTable *global;
    char *novelPath; // Probably of the format ./novels/[novel_name]/
    struct fullImage *currentImage;
    struct vnHistory *history;
};

extern struct vnState *novelState;

int executor(struct vnState *currentState);

void resetImage(struct fullImage *oldImage);

void addToHistory(const char *line, struct vnHistory *history);

#endif
