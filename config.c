#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <glib.h>
#include <fontconfig/fontconfig.h>
#include <pango/pangofc-fontmap.h>
#include "vndskinfo.h"
#include "var.h"
#include "bridge.h"
#include "gtkfuncs.h"

static GKeyFile *configs;

struct fontList {
    char **fontNames;
    int fontCount;
};

static struct fontList fonts;

static GtkWidget **fontButtons;

bool configSoundToggledOff;
bool configInstantTextOn;
bool configStartUpSkip;
bool configStartupOverride;
bool configImageToggledOff;
bool configImageForceLarge;
bool configTextForcetoImage;
int configStartUpOriginalLen;
int configMusicVolume;
int configSFXVolume;

int screenWidth;
int largeWidgetSize;
static int currentFontNumber;

void configInit(void) {
    GError *configError = NULL;
    configs = g_key_file_new();
    if (!g_key_file_load_from_file(configs, "./config.ini", G_KEY_FILE_NONE, &configError)) {
        if (configError) {
            if (configError->code != G_FILE_ERROR_NOENT) {
                fprintf(stderr, "Failed to read config file: %s\n", configError->message);
                g_error_free(configError);
                configSoundToggledOff = false;
                configMusicVolume = 100;
                configSFXVolume = 100;
                configInstantTextOn = false;
                configImageToggledOff = false;
                configImageForceLarge = false;
                configStartUpSkip = false;
                configStartupOverride = false;
                configStartUpOriginalLen = 1200;
                return;
            }
            g_error_free(configError);
            configError = NULL;
        }
    }

    configSoundToggledOff = g_key_file_get_boolean(configs, "SoundConfig", "turnedOffSound", NULL);
    configMusicVolume = g_key_file_get_integer(configs, "SoundConfig", "musicVolume", &configError);
    if (configError) {
        configMusicVolume = 100;
        g_error_free(configError);
        configError = NULL;
    }
    configSFXVolume = g_key_file_get_integer(configs, "SoundConfig", "SFXVolume", &configError);
    if (configError) {
        configSFXVolume = 100;
        g_error_free(configError);
        configError = NULL;
    }
    configInstantTextOn = g_key_file_get_boolean(configs, "TextConfig", "turnedOnIntstantText", NULL);
    configImageToggledOff = g_key_file_get_boolean(configs, "ImageConfig", "turnedOffImage", NULL);
    configImageForceLarge = g_key_file_get_boolean(configs, "ImageConfig", "forceImageSize", NULL);
    configTextForcetoImage = g_key_file_get_boolean(configs, "ImageConfig", "forceTextSize", NULL);
    configStartUpSkip = g_key_file_get_boolean(configs, "StartUpConfig", "skipTheBTOnStartup", NULL);
    configStartupOverride = g_key_file_get_boolean(configs, "StartUpConfig", "BTwasChangedKindleWide", NULL);
    configStartUpOriginalLen = g_key_file_get_integer(configs, "StartUpConfig", "defaultBTTime", NULL);
    if (!configStartUpOriginalLen) {
        configStartUpOriginalLen = 1200;
    }
    return;
}

void configButtonLabelInit(void) {
    #ifdef KINDLE_BUILD
    gtk_widget_set_sensitive(disableStartUpResetConfigButton, TRUE);
    gtk_widget_set_sensitive(BTTimeoutConfigButton, TRUE);
    #endif

    if (configSoundToggledOff) {
        gtk_menu_item_set_label(GTK_MENU_ITEM(disableSoundConfigButton), "Sound OFF");
    }
    if (configInstantTextOn) {
        gtk_menu_item_set_label(GTK_MENU_ITEM(instantTextToggle), "Instant Text ON");
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(instantTextToggle), TRUE);
    }
    if (configImageToggledOff) {
        gtk_button_set_label(GTK_BUTTON(disableImageConfigButton), "Enable Image");
    }
    if (configImageForceLarge) {
        gtk_button_set_label(GTK_BUTTON(fillImageConfigButton), "Image Size: Large");
    }
    if (configStartUpSkip) {
        gtk_button_set_label(GTK_BUTTON(disableStartUpResetConfigButton), "Enable Startup Bluetooth Reset");
        gtk_widget_set_sensitive(BTTimeoutConfigButton, FALSE);
    }
    if (configStartupOverride) {
        gtk_button_set_label(GTK_BUTTON(BTTimeoutConfigButton), "Enable Bluetooth Timeout Kindle-Wide");
        gtk_widget_set_sensitive(disableStartUpResetConfigButton, FALSE);
    }
    if (configTextForcetoImage) {
        gtk_button_set_label(GTK_BUTTON(fillTextConfigButton), "Text Box: Fit Image");
    }
    char newVolumeLabel[20];
    snprintf(newVolumeLabel, sizeof(newVolumeLabel), "Music Volume: %d", configMusicVolume);
    gtk_button_set_label(GTK_BUTTON(musicVolumeConfigButton), newVolumeLabel);
    snprintf(newVolumeLabel, sizeof(newVolumeLabel), "SFX Volume: %d", configSFXVolume);
    gtk_button_set_label(GTK_BUTTON(sfxVolumeConfigButton), newVolumeLabel);

    GdkScreen *screen = gdk_screen_get_default();
    if (!screen) {
        fprintf(stderr, "Do you guys not have screens?\n");
        return;
    }
    screenWidth = gdk_screen_get_width(screen);

    largeWidgetSize = ((screenWidth * 17) / 20) & ~1;

    return;
}

void fontListAdd(const char *newFontName) {
    FcPattern *fontPatternThing = FcPatternBuild(NULL, FC_FAMILY, FcTypeString, newFontName, (char *)0);
    FcObjectSet *fontObjectThing = FcObjectSetBuild(FC_FAMILY, (char *)0);
    FcFontSet *fontResultList = FcFontList(NULL, fontPatternThing, fontObjectThing);
    if (fontResultList->nfont > 0) {
        fonts.fontNames[fonts.fontCount] = strdup(newFontName);
        if (fonts.fontNames[fonts.fontCount]) {
            fonts.fontCount++;
        } else {
            perror("Funky RAM Stuff, adding font to list");
        }
    }
    FcFontSetDestroy(fontResultList);
    FcObjectSetDestroy(fontObjectThing);
    FcPatternDestroy(fontPatternThing);
    return;
}

void fontListInit(void) {
    FcInit();
    fonts.fontNames = malloc(sizeof(char *) * 11);
    fonts.fontNames[0] = NULL;
    fonts.fontCount = 1;

    fontListAdd("Bookerly");
    fontListAdd("Caecilia Regular");
    fontListAdd("Palatino");
    fontListAdd("Baskerville");
    fontListAdd("Amazon Ember");
    fontListAdd("Amazon Ember Serif");
    fontListAdd("Helvetica Neue LT");
    fontListAdd("Futura");
    fontListAdd("OpenDyslexic");
    fontListAdd("Atkinson Hyperlegible Next");

    fontButtons = malloc(sizeof(GtkWidget *) * 11);
    fontButtons[0] = gtk_button_new_with_label("Default");
    gtk_box_pack_start(GTK_BOX(putFontsHere), fontButtons[0], FALSE, FALSE, 3);
    g_signal_connect(fontButtons[0], "clicked", G_CALLBACK(fontChoiceButtonPressed), GINT_TO_POINTER(0));
    int i = 1;
    while (i < fonts.fontCount) {
        fontButtons[i] = gtk_button_new_with_label(fonts.fontNames[i]);
        GtkWidget *buttonLabel = gtk_bin_get_child(GTK_BIN(fontButtons[i]));
        GtkStyle *buttonStyle = gtk_widget_get_style(buttonLabel);
        PangoFontDescription *buttonFont = pango_font_description_copy(buttonStyle->font_desc);
        pango_font_description_set_family(buttonFont, fonts.fontNames[i]);
        gtk_widget_modify_font(buttonLabel, buttonFont);
        pango_font_description_free(buttonFont);
        gtk_box_pack_start(GTK_BOX(putFontsHere), fontButtons[i], FALSE, FALSE, 3);
        g_signal_connect(fontButtons[i], "clicked", G_CALLBACK(fontChoiceButtonPressed), GINT_TO_POINTER(i));
        ++i;
    }
    return;
}

void choiceFontMaker(GtkWidget *choice, gpointer fontPointer) {
    GtkWidget *choiceLabel = gtk_bin_get_child(GTK_BIN(choice));
    gtk_widget_modify_font(choiceLabel, (PangoFontDescription *)fontPointer);
    return;
}

void setFont(int fontNumber) {
    currentFontNumber = fontNumber;
    if (fontNumber != 0 || fonts.fontNames[0]) {
        GtkStyle *currentStyle = gtk_widget_get_style(textLabel);
        PangoFontDescription *newFont = pango_font_description_copy(currentStyle->font_desc);
        pango_font_description_set_family(newFont, fonts.fontNames[fontNumber]);
        gtk_widget_modify_font(textLabel, newFont);
        gtk_widget_modify_font(historyTextView, newFont);
        gtk_container_foreach(GTK_CONTAINER(choiceBox), choiceFontMaker, newFont);
        pango_font_description_free(newFont);
        char newButtonLabel[strlen(fonts.fontNames[fontNumber]) + 15];
        if (fontNumber != 0) {
            snprintf(newButtonLabel, sizeof(newButtonLabel), "Current Font: %s", fonts.fontNames[fontNumber]);
            gtk_label_set_text(GTK_LABEL(fontListButtonLeft), newButtonLabel);
        } else {
            gtk_label_set_text(GTK_LABEL(fontListButtonLeft), "Current Font: Default");
        }
    } else {
        gtk_widget_modify_font(textLabel, NULL);
        gtk_widget_modify_font(historyTextView, NULL);
        gtk_container_foreach(GTK_CONTAINER(choiceBox), choiceFontMaker, NULL);
        gtk_label_set_text(GTK_LABEL(fontListButtonLeft), "Current Font: Default");
    }
    return;
}

void setNewDefaultFont(void) {
    free(fonts.fontNames[0]);
    char defaultPath[strlen(novelState->novelPath) + 12];
    snprintf(defaultPath, sizeof(defaultPath), "%sdefault.ttf", novelState->novelPath);
    if (g_file_test(defaultPath, G_FILE_TEST_EXISTS)) {
        FcConfigAppFontClear(NULL);
        FcConfigAppFontAddFile(NULL, (FcChar8 *)defaultPath);
        int throwaway;
        FcPattern *newDefaultPattern = FcFreeTypeQuery((FcChar8 *)defaultPath, 0, NULL, &throwaway);
        if (!newDefaultPattern) {
            fonts.fontNames[0] = NULL;
            fprintf(stderr, "Couldn't read default.ttf\n");
            if (!currentFontNumber) {
                setFont(0);
            }
            return;
        }
        FcChar8 *newDefaultName;
        if (FcPatternGetString(newDefaultPattern, FC_FAMILY, 0, &newDefaultName) == FcResultMatch) {
            fonts.fontNames[0] = strdup((char *)newDefaultName);
        } else {
            fonts.fontNames[0] = NULL;
        }
        FcPatternDestroy(newDefaultPattern);
        pango_fc_font_map_cache_clear(PANGO_FC_FONT_MAP(pango_cairo_font_map_get_default()));
    } else {
        fonts.fontNames[0] = NULL;
    }
    if (!currentFontNumber) {
        setFont(0);
    }
}

void fontInit(void) {
    char *tempFontName = g_key_file_get_string(configs, "TextConfig", "currentFont", NULL);
    if (!tempFontName || tempFontName[0] == '\0') {
        setFont(0);
        g_free(tempFontName);
        return;
    } else {
        int i = 1;
        while (i < fonts.fontCount) {
            if (!strcmp(fonts.fontNames[i], tempFontName)) {
                setFont(i);
                g_free(tempFontName);
                return;
            }
            ++i;
        }
        setFont(0);
        g_free(tempFontName);
        return;
    }
}

void configOutit(void) {
    GError *configError = NULL;
    g_key_file_set_boolean(configs, "SoundConfig", "turnedOffSound", configSoundToggledOff);
    g_key_file_set_boolean(configs, "TextConfig", "turnedOnIntstantText", configInstantTextOn);
    g_key_file_set_boolean(configs, "ImageConfig", "turnedOffImage", configImageToggledOff);
    g_key_file_set_boolean(configs, "ImageConfig", "forceImageSize", configImageForceLarge);
    g_key_file_set_boolean(configs, "ImageConfig", "forceTextSize", configTextForcetoImage);
    g_key_file_set_boolean(configs, "StartUpConfig", "skipTheBTOnStartup", configStartUpSkip);
    g_key_file_set_boolean(configs, "StartUpConfig", "BTwasChangedKindleWide", configStartupOverride);

    g_key_file_set_integer(configs, "StartUpConfig", "defaultBTTime", configStartUpOriginalLen);
    g_key_file_set_integer(configs, "SoundConfig", "musicVolume", configMusicVolume);
    g_key_file_set_integer(configs, "SoundConfig", "SFXVolume", configSFXVolume);

    if (currentFontNumber) {
        g_key_file_set_string(configs, "TextConfig", "currentFont", fonts.fontNames[currentFontNumber]);
    } else {
        g_key_file_set_string(configs, "TextConfig", "currentFont", "");
    }

    gchar *configOutTemp = g_key_file_to_data(configs, NULL, &configError);
    if (configError) {
        fprintf(stderr, "Failed to inititialize config file write: %s\n", configError->message);
        g_error_free(configError);
        g_key_file_free(configs);
        return;
    }
    g_file_set_contents("./config.ini", configOutTemp, -1, &configError);
    if (configError) {
        fprintf(stderr, "Failed to write config file: %s\n", configError->message);
        g_error_free(configError);
    }
    g_free(configOutTemp);
    g_key_file_free(configs);
    return;
}
