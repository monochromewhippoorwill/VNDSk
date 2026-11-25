#ifndef VNDSKINFO_H
#define VNDSKINFO_H

#include "scrinfo.h"
#include "var.h"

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
    struct vnHistory *history;
};

extern struct vnState *novelState;

int executor(struct vnState *currentState);

#endif
