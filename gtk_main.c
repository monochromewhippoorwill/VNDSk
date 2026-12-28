#include <gtk/gtk.h>
#include <stdio.h>
#include <gst/gst.h>
#include <stdbool.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "config.h"
#include "audio.h"
#include "gtkfuncs.h"

GtkWidget *topMenu;
GtkWidget *mainWindow;
GtkWidget *pictureBoxTap;
GtkWidget *pictureBox;
GtkWidget *textBox;
GtkWidget *textLabel;
GtkWidget *choiceWindow;
GtkWidget *choiceBox;
GtkWidget *menuFileButton;
GtkWidget *fileOpenButton;
GtkWidget *fileResetButton;
GtkWidget *fileFolderButton;
GtkWidget *fileHistoryButton;
GtkWidget *quitButton;
GtkWidget *menuSaveButton;
GtkWidget *saveMenu;
GtkWidget *menuLoadButton;
GtkWidget *loadMenu;
GtkWidget *menuQuickSaveButton;
GtkWidget *menuQuickLoadButton;
GtkWidget *menuConfigButton;
GtkWidget *vnListWindow;
GtkWidget *vnListOptions;
GtkWidget *vnListPreviousPageButton;
GtkWidget *vnListNextPageButton;
GtkWidget *saveButton1;
GtkWidget *saveButton2;
GtkWidget *saveButton3;
GtkWidget *saveButton4;
GtkWidget *saveButton5;
GtkWidget *saveButtonNext;
GtkWidget *saveButtonPrevious;
GtkWidget *loadButton1;
GtkWidget *loadButton2;
GtkWidget *loadButton3;
GtkWidget *loadButton4;
GtkWidget *loadButton5;
GtkWidget *loadButtonNext;
GtkWidget *loadButtonPrevious;
GtkWidget *saveEntryWindow;
GtkWidget *saveLabelEntry;
GtkWidget *areYouSureWindow;
GtkWidget *areYouSureMessage;
GtkWidget *historyWindow;
GtkWidget *historyScroll;
GtkWidget *historyTextView;
GtkWidget *historyCloseButton;
GtkWidget *instantTextToggle;
GtkWidget *historyPageDownButton;
GtkWidget *historyPageUpButton;
GtkWidget *moreConfigButton;
GtkWidget *configWindow;
GtkWidget *startUpConfigButton;
GtkWidget *soundConfigButton;
GtkWidget *imageConfigButton;
GtkWidget *exitConfigButton;
GtkWidget *startUpConfigWindow;
GtkWidget *disableStartUpResetConfigButton;
GtkWidget *BTTimeoutConfigButton;
GtkWidget *startupBackConfigButton;
GtkWidget *soundConfigWindow;
GtkWidget *disableSoundConfigButton;
GtkWidget *soundBackConfigButton;
GtkWidget *imageConfigWindow;
GtkWidget *disableImageConfigButton;
GtkWidget *fillImageConfigButton;
GtkWidget *imageBackConfigButton;
GtkWidget *fillTextConfigButton;
GtkWidget *fontConfigButton;
GtkWidget *fontConfigWindow;
GtkWidget *fontListButton;
GtkWidget *fontBackConfigButton;
GtkWidget *fontListConfigWindow;
GtkWidget *putFontsHere;
GtkWidget *fontListBackConfigButton;
GtkWidget *fontListButtonLeft;
GtkWidget *numberEntryWindow;
GtkWidget *numberLabelEntry;
GtkWidget *musicVolumeConfigButton;
GtkWidget *sfxVolumeConfigButton;

bool audioWorking = TRUE;
bool setTimeout = FALSE;

int oldBTTimeout = 1200;

#ifdef KINDLE_BUILD

static void annoyingLogNoiseRemover(const gchar *logDomain, GLogLevelFlags logLevel, const gchar *message, gpointer userData) {
    (void)userData;
    if (strstr(message, "icon") || strstr(message, "G_IS_OBJECT") || strstr(message, "pixbuf != NULL")) {
        return;
    }
    g_log_default_handler(logDomain, logLevel, message, NULL);
    return;
}

#endif

int main(int argc, char *argv[]) {

    fprintf(stderr, "PROGRAM BEGINS\n");

    gtk_init(&argc, &argv);
    GError *error = NULL;
    if (!gst_init_check(&argc, &argv, &error)) {
        fprintf(stderr, "%s\n",error->message);
        audioWorking = FALSE;
        g_error_free(error);
        error = NULL;
    }
    configInit();
    #ifdef KINDLE_BUILD

    g_log_set_handler("Gtk", G_LOG_LEVEL_WARNING | G_LOG_LEVEL_CRITICAL, annoyingLogNoiseRemover, NULL);
    g_log_set_handler("GLib-GObject", G_LOG_LEVEL_WARNING | G_LOG_LEVEL_CRITICAL, annoyingLogNoiseRemover, NULL);
    g_log_set_handler("GLib-GIO", G_LOG_LEVEL_WARNING | G_LOG_LEVEL_CRITICAL, annoyingLogNoiseRemover, NULL);

    if (audioWorking) {
        if (configStartUpSkip || configStartupOverride) {
            fprintf(stderr, "Startup override in config\n");
            goto endOfBTFix;
        }
        int waitStat;
        char *commandLineResponse = NULL;
        if (!g_spawn_command_line_sync("sqlite3 /var/local/appreg.db \"SELECT value FROM properties WHERE handlerId='dcd' AND name='btfd.btpowersave.timeout';\"", &commandLineResponse, NULL, &waitStat, &error)) {
            fprintf(stderr, "Couldn't get timeout number, failed command: %s\n", error->message);
            g_error_free(error);
            error = NULL;
            goto endOfBTFix;
        }
        if (!WIFEXITED(waitStat)) {
            g_free(commandLineResponse);
            fprintf(stderr, "sqlite3 exited prematurely!\n");
            goto endOfBTFix;
        }
        if (WEXITSTATUS(waitStat)) {
            g_free(commandLineResponse);
            fprintf(stderr, "sqlite3 failed: %d\n", WEXITSTATUS(waitStat));
            goto endOfBTFix;
        }
        g_strstrip(commandLineResponse);
        int oldLenTemp = strtol(commandLineResponse, NULL, 10);
        g_free(commandLineResponse);
        if (!oldLenTemp) {
            fprintf(stderr, "Couldn't get current timeout number\n");
            goto endOfBTFix;
        }
        if (oldLenTemp == 86420 && !configStartupOverride) {
            fprintf(stderr, "Timeout number set to override, but overwrite is not set, setting to Kindle Default\n");
            oldBTTimeout = configStartUpOriginalLen;
            setTimeout = TRUE;
        }
        if (oldLenTemp == 86420) {
            fprintf(stderr, "Timeout number set to override, skipping startup\n");
            goto endOfBTFix;
        }
        oldBTTimeout = oldLenTemp;
        configStartUpOriginalLen = oldLenTemp;
        gchar *setCommand = g_strdup_printf("sqlite3 /var/local/appreg.db \"UPDATE properties SET value = CASE typeof(value) WHEN 'integer' THEN %d ELSE '%d' END WHERE handlerId='dcd' AND name='btfd.btpowersave.timeout';\"", 86420, 86420);
        if (!g_spawn_command_line_sync(setCommand, NULL, NULL, &waitStat, &error)) {
            fprintf(stderr, "Couldn't set new timeout number, failed command: %s\n", error->message);
            g_free(setCommand);
            g_error_free(error);
            error = NULL;
            goto endOfBTFix;
        }
        g_free(setCommand);
        if (!WIFEXITED(waitStat)) {
            fprintf(stderr, "sqlite3 set exited prematurely!\n");
            goto endOfBTFix;
        }
        if (WEXITSTATUS(waitStat)) {
            fprintf(stderr, "sqlite3 set failed: %d\n", WEXITSTATUS(waitStat));
            goto endOfBTFix;
        }
        setTimeout = TRUE;
        g_spawn_command_line_sync("restart btmanagerd", NULL, NULL, NULL, NULL);
    }
    endOfBTFix:
    #endif

    if (audioWorking) {
        setupTheSpeakerTunnel();
    }

    GtkBuilder *vndsBuild = gtk_builder_new();
    if (!gtk_builder_add_from_file(vndsBuild, "vnds.ui", &error)) {
        fprintf(stderr, "UI load failed: %s\n", error->message);
        g_error_free(error);
        return 1;
    }

    //Main Boxes
    mainWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "mainWindow"));
    topMenu = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "topMenu"));
    pictureBoxTap = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "pictureBoxTap"));
    pictureBox = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "pictureBox"));
    textBox = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "textBox"));
    textLabel = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "textLabel"));
    choiceWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "choiceWindow"));
    choiceBox = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "choiceBox"));

    //Various Housekeeping
    gtk_misc_set_alignment(GTK_MISC(textLabel), 0.0, 0.0);
    g_signal_connect(textBox, "button-press-event", G_CALLBACK(textAreaPressed), NULL);
    g_signal_connect(textBox, "button-release-event", G_CALLBACK(textAreaReleased), NULL);

    //Menu Items
    menuFileButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "menuFileButton"));
    fileOpenButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fileOpenButton"));
    fileResetButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fileResetButton"));
    fileFolderButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fileFolderButton"));
    fileHistoryButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fileHistoryButton"));
    quitButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "quitButton"));
    menuSaveButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "menuSaveButton"));
    saveMenu = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "saveMenu"));
    menuLoadButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "menuLoadButton"));
    loadMenu = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "loadMenu"));
    menuQuickSaveButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "menuQuickSaveButton"));
    menuQuickLoadButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "menuQuickLoadButton"));
    menuConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "menuConfigButton"));
    instantTextToggle = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "instantTextToggle"));
    moreConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "moreConfigButton"));

    //Save/Load buttons
    saveButton1 = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "saveButton1"));
    saveButton2 = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "saveButton2"));
    saveButton3 = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "saveButton3"));
    saveButton4 = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "saveButton4"));
    saveButton5 = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "saveButton5"));
    saveButtonNext = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "saveButtonNext"));
    saveButtonPrevious = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "saveButtonPrevious"));
    loadButton1 = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "loadButton1"));
    loadButton2 = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "loadButton2"));
    loadButton3 = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "loadButton3"));
    loadButton4 = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "loadButton4"));
    loadButton5 = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "loadButton5"));
    loadButtonNext = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "loadButtonNext"));
    loadButtonPrevious = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "loadButtonPrevious"));

    //Config Widget
    configWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "configWindow"));
    startUpConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "startUpConfigButton"));
    soundConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "soundConfigButton"));
    imageConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "imageConfigButton"));
    exitConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "exitConfigButton"));
    startUpConfigWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "startUpConfigWindow"));
    disableStartUpResetConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "disableStartUpResetConfigButton"));
    BTTimeoutConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "BTTimeoutConfigButton"));
    startupBackConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "startupBackConfigButton"));
    soundConfigWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "soundConfigWindow"));
    disableSoundConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "disableSoundConfigButton"));
    soundBackConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "soundBackConfigButton"));
    imageConfigWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "imageConfigWindow"));
    disableImageConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "disableImageConfigButton"));
    fillImageConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fillImageConfigButton"));
    imageBackConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "imageBackConfigButton"));
    fillTextConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fillTextConfigButton"));
    fontConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fontConfigButton"));
    fontConfigWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fontConfigWindow"));
    fontListButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fontListButton"));
    fontBackConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fontBackConfigButton"));
    fontListConfigWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fontListConfigWindow"));
    putFontsHere = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "putFontsHere"));
    fontListBackConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fontListBackConfigButton"));
    fontListButtonLeft = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "fontListButtonLeft"));
    musicVolumeConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "musicVolumeConfigButton"));
    sfxVolumeConfigButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "sfxVolumeConfigButton"));

    configButtonLabelInit();
    fontListInit();

    #ifdef KINDLE_BUILD
    GdkColor white;
    gdk_color_parse("#ffffff", &white);
    gtk_widget_modify_bg(textBox, GTK_STATE_NORMAL, &white);
    gtk_widget_modify_bg(textLabel, GTK_STATE_NORMAL, &white);
    gtk_widget_modify_bg(choiceWindow, GTK_STATE_NORMAL, &white);
    gtk_widget_modify_bg(choiceBox, GTK_STATE_NORMAL, &white);
    gtk_widget_modify_bg(pictureBox, GTK_STATE_NORMAL, &white);
    gtk_widget_set_size_request(menuFileButton, (screenWidth * 7) / 50, -1);
    gtk_widget_set_size_request(menuSaveButton, (screenWidth * 7) / 50, -1);
    gtk_widget_set_size_request(menuLoadButton, (screenWidth * 7) / 50, -1);
    gtk_widget_set_size_request(menuQuickSaveButton, (screenWidth * 11) / 50, -1);
    gtk_widget_set_size_request(menuQuickLoadButton, (screenWidth * 11) / 50, -1);
    gtk_widget_set_size_request(menuConfigButton, (screenWidth * 7) / 50, -1);
    #endif

    gtk_widget_set_size_request(saveMenu, (screenWidth * 13) / 20, -1);
    gtk_widget_set_size_request(loadMenu, (screenWidth * 13) / 20, -1);
    gtk_label_set_ellipsize(GTK_LABEL(gtk_bin_get_child(GTK_BIN(saveButton1))), PANGO_ELLIPSIZE_END);
    gtk_label_set_ellipsize(GTK_LABEL(gtk_bin_get_child(GTK_BIN(saveButton2))), PANGO_ELLIPSIZE_END);
    gtk_label_set_ellipsize(GTK_LABEL(gtk_bin_get_child(GTK_BIN(saveButton3))), PANGO_ELLIPSIZE_END);
    gtk_label_set_ellipsize(GTK_LABEL(gtk_bin_get_child(GTK_BIN(saveButton4))), PANGO_ELLIPSIZE_END);
    gtk_label_set_ellipsize(GTK_LABEL(gtk_bin_get_child(GTK_BIN(saveButton5))), PANGO_ELLIPSIZE_END);
    gtk_label_set_ellipsize(GTK_LABEL(gtk_bin_get_child(GTK_BIN(loadButton1))), PANGO_ELLIPSIZE_END);
    gtk_label_set_ellipsize(GTK_LABEL(gtk_bin_get_child(GTK_BIN(loadButton2))), PANGO_ELLIPSIZE_END);
    gtk_label_set_ellipsize(GTK_LABEL(gtk_bin_get_child(GTK_BIN(loadButton3))), PANGO_ELLIPSIZE_END);
    gtk_label_set_ellipsize(GTK_LABEL(gtk_bin_get_child(GTK_BIN(loadButton4))), PANGO_ELLIPSIZE_END);
    gtk_label_set_ellipsize(GTK_LABEL(gtk_bin_get_child(GTK_BIN(loadButton5))), PANGO_ELLIPSIZE_END);

    //VN Selector Window
    vnListWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "vnListWindow"));
    vnListOptions = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "vnListOptions"));
    vnListPreviousPageButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "vnListPreviousPageButton"));
    vnListNextPageButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "vnListNextPageButton"));

    //Save Entry Stuff
    saveEntryWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "saveEntryWindow"));
    saveLabelEntry = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "saveLabelEntry"));

    //Number Entry
    numberEntryWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "numberEntryWindow"));
    numberLabelEntry = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "numberLabelEntry"));

    //Are You Sure?
    areYouSureWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "areYouSureWindow"));
    areYouSureMessage = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "areYouSureMessage"));

    //History
    historyWindow = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "historyWindow"));
    historyScroll = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "historyScroll"));
    historyTextView = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "historyTextView"));
    historyCloseButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "historyCloseButton"));
    historyPageUpButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "historyPageUpButton"));
    historyPageDownButton = GTK_WIDGET(gtk_builder_get_object(vndsBuild, "historyPageDownButton"));

    g_object_unref(vndsBuild);
    g_signal_connect(mainWindow, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    g_signal_connect(fileOpenButton, "activate", G_CALLBACK(fileOpenButtonPressed), NULL);
    g_signal_connect(fileResetButton, "activate", G_CALLBACK(resetButtonPressed), NULL);
    g_signal_connect(fileHistoryButton, "activate", G_CALLBACK(historyButtonPressed), NULL);
    g_signal_connect(instantTextToggle, "toggled", G_CALLBACK(instantTextSetter), NULL);
    g_signal_connect(vnListWindow, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(historyWindow, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(historyCloseButton, "clicked", G_CALLBACK(historyCloseButtonPressed), NULL);
    g_signal_connect(historyPageUpButton, "clicked", G_CALLBACK(historyPageUpButtonClicked), NULL);
    g_signal_connect(historyPageDownButton, "clicked", G_CALLBACK(historyPageDownButtonClicked), NULL);
    g_signal_connect(menuQuickSaveButton, "activate", G_CALLBACK(saveButtonPressed), GINT_TO_POINTER(0));
    g_signal_connect(menuQuickLoadButton, "activate", G_CALLBACK(loadButtonPressed), GINT_TO_POINTER(0));
    g_signal_connect(saveButtonNext, "button-release-event", G_CALLBACK(nextSaveLoadPageReleased), NULL);
    g_signal_connect(loadButtonNext, "button-release-event", G_CALLBACK(nextSaveLoadPageReleased), NULL);
    g_signal_connect(saveButtonPrevious, "button-release-event", G_CALLBACK(nextSaveLoadPageReleased), NULL);
    g_signal_connect(loadButtonPrevious, "button-release-event", G_CALLBACK(nextSaveLoadPageReleased), NULL);
    g_signal_connect(saveLabelEntry, "button-press-event", G_CALLBACK(getKeyboard), NULL);
    g_signal_connect(numberLabelEntry, "button-press-event", G_CALLBACK(getNumpad), NULL);
    g_signal_connect(quitButton, "activate", G_CALLBACK(quitButtonPressed), NULL);

    //Config Menu Signals
    g_signal_connect(moreConfigButton, "activate", G_CALLBACK(moreConfigButtonPressed), NULL);
    g_signal_connect(disableSoundConfigButton, "activate", G_CALLBACK(soundConfigTogglePressed), NULL);
    g_signal_connect(exitConfigButton, "clicked", G_CALLBACK(exitConfigButtonPressed), NULL);
    g_signal_connect(soundConfigButton, "clicked", G_CALLBACK(soundConfigButtonPressed), NULL);
    g_signal_connect(imageConfigButton, "clicked", G_CALLBACK(imageConfigButtonPressed), NULL);
    g_signal_connect(startUpConfigButton, "clicked", G_CALLBACK(startUpConfigButtonPressed), NULL);
    g_signal_connect(fontConfigButton, "clicked", G_CALLBACK(fontConfigButtonPressed), NULL);
    g_signal_connect(fontListButton, "clicked", G_CALLBACK(fontListButtonPressed), NULL);
    g_signal_connect(startupBackConfigButton, "clicked", G_CALLBACK(backToConfigMenu), NULL);
    g_signal_connect(soundBackConfigButton, "clicked", G_CALLBACK(backToConfigMenu), NULL);
    g_signal_connect(imageBackConfigButton, "clicked", G_CALLBACK(backToConfigMenu), NULL);
    g_signal_connect(fontBackConfigButton, "clicked", G_CALLBACK(backToConfigMenu), NULL);
    g_signal_connect(fontListBackConfigButton, "clicked", G_CALLBACK(backToConfigMenu), NULL);
    g_signal_connect(disableStartUpResetConfigButton, "clicked", G_CALLBACK(startupBluetoothButtonPressed), NULL);
    g_signal_connect(BTTimeoutConfigButton, "clicked", G_CALLBACK(bluetoothTimeoutButtonPressed), NULL);
    g_signal_connect(disableImageConfigButton, "clicked", G_CALLBACK(disableImageButtonPressed), NULL);
    g_signal_connect(fillImageConfigButton, "clicked", G_CALLBACK(fillImageTogglePressed), NULL);
    g_signal_connect(fillTextConfigButton, "clicked", G_CALLBACK(fillTextTogglePressed), NULL);
    g_signal_connect(configWindow, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(startUpConfigWindow, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(imageConfigWindow, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(soundConfigWindow, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(fontConfigWindow, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(fontListConfigWindow, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(musicVolumeConfigButton, "clicked", G_CALLBACK(musicVolumeButtonPressed), NULL);
    g_signal_connect(sfxVolumeConfigButton, "clicked", G_CALLBACK(sfxVolumeButtonPressed), NULL);

    fontInit();

    gtk_widget_show_all(mainWindow);
    gtk_widget_hide(choiceWindow);
    gtk_main();

    #ifdef KINDLE_BUILD
    if (setTimeout) {
        int waitStat;
        gchar *unsetCommand = NULL;
        if (oldBTTimeout != 86420) {
            unsetCommand = g_strdup_printf("sqlite3 /var/local/appreg.db \"UPDATE properties SET value = CASE typeof(value) WHEN 'integer' THEN %d ELSE '%d' END WHERE handlerId='dcd' AND name='btfd.btpowersave.timeout';\"", oldBTTimeout, oldBTTimeout);
        } else {
            unsetCommand = g_strdup_printf("sqlite3 /var/local/appreg.db \"UPDATE properties SET value = CASE typeof(value) WHEN 'integer' THEN %d ELSE '%d' END WHERE handlerId='dcd' AND name='btfd.btpowersave.timeout';\"", 1200, 1200);
        }
        if (!g_spawn_command_line_sync(unsetCommand, NULL, NULL, &waitStat, &error)) {
            fprintf(stderr, "Couldn't reset timeout number, failed command: %s\n", error->message);
            g_free(unsetCommand);
            g_error_free(error);
            error = NULL;
            goto endOfBTReset;
        }
        g_free(unsetCommand);
        if (!WIFEXITED(waitStat)) {
            fprintf(stderr, "sqlite3 reset exited prematurely!\n");
            goto endOfBTReset;
        }
        if (WEXITSTATUS(waitStat)) {
            fprintf(stderr, "sqlite3 reset failed: %d\n", WEXITSTATUS(waitStat));
            goto endOfBTReset;
        }
        g_spawn_command_line_sync("restart btmanagerd", NULL, NULL, NULL, NULL);
    }
    endOfBTReset:
    #endif

    configOutit();

    unlink(PIPE_PATH);
    fprintf(stderr, "PROGRAM ENDS\n");
    return 0;
}
