#ifndef VNDSKINFO_H
#define VNDSKINFO_H

#include "scrinfo.h"
#include "var.h"

struct vnState {
    struct instructionsList *script;
    int scriptSize;
    int currentScriptPoint;
    char *scriptName;
    struct labelPositions *labels;
    int labelCount;
    struct varsTable *local;
    struct varsTable *global;
    char *novelPath; // Probably of the for ./novels/[novel_name]/
};

#endif
