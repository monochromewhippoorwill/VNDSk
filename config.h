#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

extern bool configSoundToggledOff;
extern bool configInstantTextOn;
extern bool configStartUpSkip;
extern bool configStartupOverride;
extern bool configImageToggledOff;
extern bool configImageForceLarge;
extern bool configTextForcetoImage;
extern int configStartUpOriginalLen;
extern int configMusicVolume;
extern int configSFXVolume;

extern int screenWidth;
extern int largeWidgetSize;

extern bool setTimeout;
extern int oldBTTimeout;

void configInit(void);
void configButtonLabelInit(void);
void configOutit(void);
void fontListInit(void);
void setFont(int fontNumber);
void setNewDefaultFont(void);
void fontInit(void);

#endif
