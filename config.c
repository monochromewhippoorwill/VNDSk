#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <glib.h>
#include "vndskinfo.h"
#include "var.h"
#include "bridge.h"
#include "gtkfuncs.h"

static GKeyFile *configs;

bool configSoundToggledOff;
bool configInstantTextOn;
bool configStartUpSkip;
bool configStartupOverride;
bool configImageToggledOff;
bool configImageForceLarge;
bool configTextForcetoImage;
int configStartUpOriginalLen;

int screenWidth;
int largeWidgetSize;

void configInit(void) {
    GError *configError = NULL;
    configs = g_key_file_new();
    if (!g_key_file_load_from_file(configs, "./config.ini", G_KEY_FILE_NONE, &configError)) {
        if (configError) {
            if (configError->code != G_FILE_ERROR_NOENT) {
                fprintf(stderr, "Failed to read config file: %s\n", configError->message);
                g_error_free(configError);
                configSoundToggledOff = false;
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

    GdkScreen *screen = gdk_screen_get_default();
    if (!screen) {
        fprintf(stderr, "Do you guys not have screens?\n");
        return;
    }
    screenWidth = gdk_screen_get_width(screen);

    largeWidgetSize = ((screenWidth * 17) / 20) & ~1;

    return;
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
