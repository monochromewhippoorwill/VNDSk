#ifndef SCRINFO_H
#define SCRINFO_H
#define MAX_LINE 1024

enum command {BG, SI, SO, MU, TE, CH, SV, GV, JP, DL, RD, LB, GT, FCT, CT, IF, FI};

struct instructionsList {
    enum command cmd;
    int match;
    char *arg;
};

void cleanInstructionsList(struct instructionsList *list, int count);

struct instructionsList *scrint(const char *scrFileLoc, int *outCount);

#endif
