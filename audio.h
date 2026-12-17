#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

#define PIPE_PATH "/tmp/VNDSkMusicTunnel"

#ifdef GST10
#define FORMAT_TEXT "audio/x-raw, format=S16LE, layout=interleaved, rate=44100, channels=2"
#else
#define FORMAT_TEXT "audio/x-raw-int, endianness=1234, signed=true, width=16, depth=16, rate=44100, channels=2"
#endif

#ifdef KINDLE_BUILD
#define SINK_TEXT "mixersink"
#else
#define SINK_TEXT "autoaudiosink"
#endif

extern bool audioWorking;

void setupTheSpeakerTunnel(void);
void playAnMP3(char *mp3Name);
void playAnAAC(char *aacName, int repeatNumber);
void playAnOGG(char *oggName, int repeatNumber);
void musicStopper(void);
void sfxStopper(void);

struct saveMusicOut {
    char *musicSaveName;
    char *sfxSaveName;
    int saveRepeat;
};

struct saveMusicOut musicSaveInfo(void);

#endif
