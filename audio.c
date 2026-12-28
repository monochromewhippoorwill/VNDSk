#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <glib.h>
#include <unistd.h>
#include <gst/gst.h>
#include <pthread.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <errno.h>
#include <neaacdec.h>
#include "vndskinfo.h"
#include "gtkfuncs.h"
#include "config.h"
#include "var.h"
#include "bridge.h"
#include "miniaudio.h"
#include "audio.h"

static GstElement *pipeElement;

struct soundStruct {
    pthread_mutex_t lock;
    ma_decoder *music;
    int musicPlaying;
    ma_data_source *sfx;
    int repeatNumber;
    int sfxIsDecoder;
};

static struct soundStruct soundInfo;

static pthread_t pipeThreadID;

static char *musicName = NULL;
static char *sfxName = NULL;
static int repeatSFX = 0;

void *musicThread(void *roadToNowhere) {
    (void)roadToNowhere;
    int thePipe = open(PIPE_PATH, O_WRONLY);
    if (thePipe == -1) {
        audioWorking = FALSE;
        perror("Couldn't start music thread");
        return NULL;
    }
    if (syscall(SYS_fcntl, thePipe, 1031, 8192) == -1) {
        audioWorking = FALSE;
        perror("Couldn't make buffer smaller");
    }
    ma_int16 musicChunk[2048];
    ma_int16 sfxChunk[2048];
    ma_uint64 readFrames;
    while ("all is well") {
        memset(musicChunk, 0, sizeof(musicChunk));
        memset(sfxChunk, 0, sizeof(sfxChunk));
        pthread_mutex_lock(&soundInfo.lock);
        if (!configSoundToggledOff) {
            if (soundInfo.musicPlaying) {
                ma_data_source_read_pcm_frames((ma_data_source *)soundInfo.music, musicChunk, 1024, &readFrames);
                if (readFrames < 1024) {
                    ma_data_source_seek_to_pcm_frame((ma_data_source *)soundInfo.music, 0);
                    ma_data_source_read_pcm_frames((ma_data_source *)soundInfo.music, &(musicChunk[readFrames * 2]), 1024 - readFrames, NULL);
                }
            }
            if (soundInfo.repeatNumber) {
                ma_data_source_read_pcm_frames(soundInfo.sfx, sfxChunk, 1024, &readFrames);
                if (readFrames < 1024 && --soundInfo.repeatNumber) {
                    ma_data_source_seek_to_pcm_frame(soundInfo.sfx, 0);
                    ma_data_source_read_pcm_frames(soundInfo.sfx, &(sfxChunk[readFrames * 2]), 1024 - readFrames, NULL);
                }
            }
            int i = 0;
            while (i < 2048) {
                int sum = (musicChunk[i] * configMusicVolume / 200) + (sfxChunk[i] * configSFXVolume / 200);
                if (sum > 32767) {
                    sum = 32767;
                } else if (sum < -32768) {
                    sum = -32768;
                }
                musicChunk[i] = sum;
                ++i;
            }
        }
        pthread_mutex_unlock(&soundInfo.lock);
        if (write(thePipe, musicChunk, sizeof(musicChunk)) == -1) {
            audioWorking = FALSE;
            perror("Music pipe write failed!");
            return NULL;
        }
    }
}

void setupTheSpeakerTunnel(void) {
    GError *error = NULL;
    if (unlink(PIPE_PATH) && errno != ENOENT) {
        audioWorking = FALSE;
        perror("Couldn't remove old FIFO");
        return;
    }
    if (mkfifo(PIPE_PATH, 0600)) {
        audioWorking = FALSE;
        perror("Couldn't set up FIFO");
        return;
    }
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        audioWorking = FALSE;
        perror("Couldn't make the pipes clean");
        return;
    }

    char descriptPipe[strlen(PIPE_PATH) + 512];
    snprintf(descriptPipe, sizeof(descriptPipe), "filesrc location=%s ! " FORMAT_TEXT " ! queue max-size-buffers=2 max-size-bytes=0 max-size-time=0 ! " SINK_TEXT, PIPE_PATH);
    pipeElement = gst_parse_launch(descriptPipe, &error);
    if (error) {
        audioWorking = FALSE;
        fprintf(stderr, "Couldn't set up pipe element: %s\n", error->message);
        g_error_free(error);
        return;
    }
    pthread_mutex_init(&soundInfo.lock, NULL);
    int rc = pthread_create(&pipeThreadID, NULL, musicThread, NULL);
    if(rc) {
        audioWorking = FALSE;
        fprintf(stderr, "Failed to start thread, %s\n", strerror(rc));
        return;
    }
    if (gst_element_set_state(pipeElement, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE) {
        audioWorking = FALSE;
        fprintf(stderr, "Failed to start audio\n");
    }
    return;
}

void playAnMP3(char *mp3Name) {
    if (!audioWorking) {
        return;
    }


    char mp3Path[strlen(novelState->novelPath) + 6 + strlen(mp3Name) + 1];
    snprintf(mp3Path, sizeof(mp3Path), "%ssound/%s", novelState->novelPath, mp3Name);

    ma_uint64 mp3Frames;
    ma_decoder *mp3Decode = malloc(sizeof(ma_decoder));
    if (!mp3Decode) {
        perror("FRS, init mp3 Decode");
        return;
    }
    ma_decoder_config mp3Config = ma_decoder_config_init(ma_format_s16, 2, 44100);
    ma_result result = ma_decoder_init_file(mp3Path, &mp3Config, mp3Decode);
    if (result == MA_SUCCESS) {
        result = ma_decoder_get_length_in_pcm_frames(mp3Decode, &mp3Frames);
        if(result == MA_SUCCESS) {
            pthread_mutex_lock(&soundInfo.lock);
            if (soundInfo.music) {
                ma_decoder_uninit(soundInfo.music);
                free(soundInfo.music);
            }
            soundInfo.music = mp3Decode;
            soundInfo.musicPlaying = 1;
            pthread_mutex_unlock(&soundInfo.lock);
            if (musicName) {
                free(musicName);
            }
            musicName = strdup(mp3Name);
            return;
        }
        char temp[500];
        snprintf(temp, sizeof(temp), "Failure getting length! Error number %d", (int)result);
        addToHistory(temp, novelState->history);
        ma_decoder_uninit(mp3Decode);
        free(mp3Decode);
        return;
    }
    char temp[500];
    snprintf(temp, sizeof(temp), "Failure opening file %s! Error number %d", mp3Path, (int)result);
    addToHistory(temp, novelState->history);
    free(mp3Decode);
    return;
}

void playAnAAC(char *aacName, int repeatNumber) {
    if (!audioWorking) {
        return;
    }

    char aacPath[strlen(novelState->novelPath) + 6 + strlen(aacName) + 1];
    snprintf(aacPath, sizeof(aacPath), "%ssound/%s", novelState->novelPath, aacName);

    FILE *aacFile = fopen(aacPath, "rb");
    if (!aacFile) {
        perror("Couldn't open AAC file");
        return;
    }
    fseek(aacFile, 0, SEEK_END);
    long aacSize = ftell(aacFile);
    if (aacSize == -1) {
        perror("Couldn't read AAC file size");
        fclose(aacFile);
        return;
    }
    rewind(aacFile);
    unsigned char *aacBuffer = malloc(aacSize);
    if (!aacBuffer) {
        perror("Couldn't make AAC file buffer");
        fclose(aacFile);
        return;
    }
    if (fread(aacBuffer, 1, aacSize, aacFile) != aacSize) {
        fprintf(stderr, "Couldn't read AAC file\n");
        free(aacBuffer);
        fclose(aacFile);
        return;
    }
    fclose(aacFile);

    NeAACDecHandle aacDecHandle = NeAACDecOpen();
    if(!aacDecHandle) {
        fprintf(stderr, "Couldn't make AAC Decoder Handle\n");
        free(aacBuffer);
        return;
    }
    NeAACDecConfigurationPtr aacDecConfig = NeAACDecGetCurrentConfiguration(aacDecHandle);
    aacDecConfig->outputFormat = FAAD_FMT_16BIT;
    if(!NeAACDecSetConfiguration(aacDecHandle, aacDecConfig)) {
        fprintf(stderr, "Couldn't make AAC Config\n");
        NeAACDecClose(aacDecHandle);
        free(aacBuffer);
        return;
    }
    unsigned long aacRate;
    unsigned char aacChannelCount;
    long aacOffset = NeAACDecInit(aacDecHandle, aacBuffer, aacSize, &aacRate, &aacChannelCount);
    if (aacOffset < 0) {
        fprintf(stderr, "Couldn't find AAC Offset\n");
        NeAACDecClose(aacDecHandle);
        free(aacBuffer);
        return;
    }
    ma_uint64 totalFrames = 0;
    ma_int16 *aacMAConvert = NULL;
    size_t aacSampleCount = 0;
    NeAACDecFrameInfo aacFrameInfo;
    while (aacOffset < aacSize) {
        ma_int16 *convertedSample = NeAACDecDecode(aacDecHandle, &aacFrameInfo, aacBuffer + aacOffset, aacSize - aacOffset);
        if (aacFrameInfo.error) {
            fprintf(stderr, "Failed during AAC frame generation: %s\n", NeAACDecGetErrorMessage(aacFrameInfo.error));
            NeAACDecClose(aacDecHandle);
            free(aacMAConvert);
            free(aacBuffer);
            return;
        }
        if (!aacFrameInfo.bytesconsumed) {
            fprintf(stderr, "Bad AAC Frame\n");
            NeAACDecClose(aacDecHandle);
            free(aacMAConvert);
            free(aacBuffer);
            return;
        }
        aacOffset += aacFrameInfo.bytesconsumed;
        if (aacFrameInfo.samples == 0) {
            continue;
        }
        aacMAConvert = realloc(aacMAConvert, (aacSampleCount + aacFrameInfo.samples) * sizeof(ma_int16));
        if (!aacMAConvert) {
            perror("Failed to get full AAC file");
            NeAACDecClose(aacDecHandle);
            free(aacMAConvert);
            free(aacBuffer);
            return;
        }
        memcpy(aacMAConvert + aacSampleCount, convertedSample, aacFrameInfo.samples * sizeof(ma_int16));
        aacSampleCount += aacFrameInfo.samples;
        totalFrames += (aacFrameInfo.samples / aacFrameInfo.channels);
    }
    NeAACDecClose(aacDecHandle);
    free(aacBuffer);

    if (totalFrames == 0) {
        fprintf(stderr, "Empty AAC\n");
        free(aacMAConvert);
        return;
    }
    bool alreadyStereo = FALSE;
    int sampleMult = 1;
    int rateMult = 1;
    if (44100 % aacFrameInfo.samplerate == 0) {
        rateMult = 44100 / aacFrameInfo.samplerate;
        sampleMult *= rateMult;
    } else {
        fprintf(stderr, "Bad AAC sample rate\n");
        free(aacMAConvert);
        return;
    }
    if (aacFrameInfo.channels == 1) {
        sampleMult *= 2;
    } else if (aacFrameInfo.channels != 2) {
        fprintf(stderr, "Bad AAC channel count\n");
        free(aacMAConvert);
        return;
    } else {
        alreadyStereo = TRUE;
    }
    ma_int16 *aacMAFinal = NULL;
    if (sampleMult == 1) {
        aacMAFinal = aacMAConvert;
    } else {
        aacMAFinal = malloc(aacSampleCount * sampleMult * sizeof(ma_int16));
        if (!aacMAFinal) {
            perror("Couldn't init final AAC decoded");
            free(aacMAConvert);
            return;
        }
        size_t i = 0;
        while (i < aacSampleCount) {
            if (alreadyStereo) {
                int currentLeft = aacMAConvert[i];
                int currentRight = aacMAConvert[i + 1];
                int nextLeft = currentLeft;
                int nextRight = currentRight;
                if (i + 3 < aacSampleCount) {
                    nextLeft = aacMAConvert[i + 2];
                    nextRight = aacMAConvert[i + 3];
                }
                int f = 0;
                while (f < rateMult) {
                    aacMAFinal[(i * sampleMult) + (2 * f)] = currentLeft + ((nextLeft - currentLeft) * f) / rateMult;
                    aacMAFinal[(i * sampleMult) + (2 * f) + 1] = currentRight + ((nextRight - currentRight) * f) / rateMult;
                    f++;
                }
                i += 2;
            } else {
                int current = aacMAConvert[i];
                int next = current;
                if (i + 1 < aacSampleCount) {
                    next = aacMAConvert[i + 1];
                }
                int f = 0;
                while (f < rateMult) {
                    ma_int16 value = current + ((next - current) * f) / rateMult;
                    aacMAFinal[(i * sampleMult) + (2 * f)] = value;
                    aacMAFinal[(i * sampleMult) + (2 * f) + 1] = value;
                    f++;
                }
                i++;
            }
        }
        free(aacMAConvert);
    }
    ma_audio_buffer_config aacMAConfig = ma_audio_buffer_config_init(ma_format_s16, 2, (aacSampleCount * sampleMult) / 2, aacMAFinal, NULL);
    ma_audio_buffer *aacMABuffer = NULL;
    ma_result result = ma_audio_buffer_alloc_and_init(&aacMAConfig, &aacMABuffer);
    free(aacMAFinal);
    if (result != MA_SUCCESS) {
        fprintf(stderr, "Couldn't initialize MABuffer: Error number %d\n", (int)result);
        return;
    }


    pthread_mutex_lock(&soundInfo.lock);
    if (soundInfo.sfx) {
        if (soundInfo.sfxIsDecoder) {
            ma_decoder_uninit((ma_decoder *)soundInfo.sfx);
            free(soundInfo.sfx);
        } else {
            ma_audio_buffer_uninit_and_free((ma_audio_buffer *)soundInfo.sfx);
        }
    }
    soundInfo.sfx = (ma_data_source *)aacMABuffer;
    soundInfo.sfxIsDecoder = FALSE;
    if (!repeatNumber) {
        repeatNumber = 1;
    }
    soundInfo.repeatNumber = repeatNumber;
    pthread_mutex_unlock(&soundInfo.lock);
    if (sfxName) {
        free(sfxName);
        repeatSFX = 0;
        sfxName = NULL;
    }
    if (repeatNumber < 0) {
        sfxName = strdup(aacName);
        if (sfxName) {
            repeatSFX = repeatNumber;
        }
    }
    return;

}

void playAnOGG(char *oggName, int repeatNumber) {
    if (!audioWorking) {
        return;
    }

    char oggPath[strlen(novelState->novelPath) + 6 + strlen(oggName) + 1];
    snprintf(oggPath, sizeof(oggPath), "%ssound/%s", novelState->novelPath, oggName);

    ma_uint64 oggFrames;
    ma_decoder *oggDecode = malloc(sizeof(ma_decoder));
    if (!oggDecode) {
        perror("FRS, init ogg Decode");
        return;
    }
    ma_decoder_config oggConfig = ma_decoder_config_init(ma_format_s16, 2, 44100);
    ma_result result = ma_decoder_init_file(oggPath, &oggConfig, oggDecode);
    if (result == MA_SUCCESS) {
        result = ma_decoder_get_length_in_pcm_frames(oggDecode, &oggFrames);
        if(result == MA_SUCCESS) {
            pthread_mutex_lock(&soundInfo.lock);
            if (soundInfo.sfx) {
                if (soundInfo.sfxIsDecoder) {
                    ma_decoder_uninit((ma_decoder *)soundInfo.sfx);
                    free(soundInfo.sfx);
                } else {
                    ma_audio_buffer_uninit_and_free((ma_audio_buffer *)soundInfo.sfx);
                }
            }
            soundInfo.sfx = (ma_data_source *)oggDecode;
            soundInfo.sfxIsDecoder = TRUE;
            if (!repeatNumber) {
                repeatNumber = 1;
            }
            soundInfo.repeatNumber = repeatNumber;
            pthread_mutex_unlock(&soundInfo.lock);
            if (sfxName) {
                free(sfxName);
                repeatSFX = 0;
                sfxName = NULL;
            }
            if (repeatNumber < 0) {
                sfxName = strdup(oggName);
                if (sfxName) {
                    repeatSFX = repeatNumber;
                }
            }
            return;
        }
        char temp[500];
        snprintf(temp, sizeof(temp), "Failure getting length! Error number %d", (int)result);
        addToHistory(temp, novelState->history);
        ma_decoder_uninit(oggDecode);
        free(oggDecode);
        return;
    }
    char temp[500];
    snprintf(temp, sizeof(temp), "Failure opening file %s! Error number %d", oggPath, (int)result);
    addToHistory(temp, novelState->history);
    free(oggDecode);
    return;
}

void musicStopper(void) {
    pthread_mutex_lock(&soundInfo.lock);
    if (soundInfo.music) {
        ma_decoder_uninit(soundInfo.music);
        free(soundInfo.music);
        soundInfo.music = NULL;
    }
    soundInfo.musicPlaying = 0;
    pthread_mutex_unlock(&soundInfo.lock);
    if (musicName) {
        free(musicName);
    }
    musicName = NULL;
    return;
}

void sfxStopper(void) {
    pthread_mutex_lock(&soundInfo.lock);
    if (soundInfo.sfx) {
        if (soundInfo.sfxIsDecoder) {
            ma_decoder_uninit((ma_decoder *)soundInfo.sfx);
            free(soundInfo.sfx);
        } else {
            ma_audio_buffer_uninit_and_free((ma_audio_buffer *)soundInfo.sfx);
        }
        soundInfo.sfx = NULL;
    }
    soundInfo.repeatNumber = 0;
    pthread_mutex_unlock(&soundInfo.lock);
    if (sfxName) {
        free(sfxName);
    }
    sfxName = NULL;
    repeatSFX = 0;
    return;
}

struct saveMusicOut musicSaveInfo(void) {
    struct saveMusicOut outStruct;
    outStruct.musicSaveName = musicName;
    outStruct.sfxSaveName = sfxName;
    outStruct.saveRepeat = repeatSFX;
    return outStruct;
}
