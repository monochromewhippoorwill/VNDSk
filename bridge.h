#ifndef BRIDGE_H
#define BRIDGE_H

#include <stdbool.h>

struct vnState;

struct varsTable;

extern int pauseInt;

void runScript(bool isTap);

float imageBox(int baseWidth, int baseHeight);

void initNovel(const char *pathToNovel);

char *saveOuter(char *saveInput, const char *searchString);

void saveLoader(const int saveNum, struct vnState *loadState);

void saveMaker(const int saveNum, struct vnState *saveState, const char *saveLabel);

void globalSaver(const struct varsTable *global);

void globalLoader(struct varsTable **global);

#endif
