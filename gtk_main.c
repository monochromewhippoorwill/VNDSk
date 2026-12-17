#include <gtk/gtk.h>
#include <stdio.h>
#include <gst/gst.h>
#include <stdbool.h>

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

bool audioWorking = TRUE;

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

    GdkScreen *screen = gdk_screen_get_default();
    if (!screen) {
        fprintf(stderr, "Do you guys not have screens?\n");
        return 0;
    }
    int screenWidth = gdk_screen_get_width(screen);

    #ifdef KINDLE_BUILD
    GdkColor white;
    gdk_color_parse("#ffffff", &white); // "white" also works
    gtk_widget_modify_bg(textBox, GTK_STATE_NORMAL, &white);
    gtk_widget_modify_bg(textLabel, GTK_STATE_NORMAL, &white);
    gtk_widget_modify_bg(choiceWindow, GTK_STATE_NORMAL, &white);
    gtk_widget_modify_bg(choiceBox, GTK_STATE_NORMAL, &white);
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
    g_signal_connect(quitButton, "activate", G_CALLBACK(quitButtonPressed), NULL);

    gtk_widget_show_all(mainWindow);
    gtk_widget_hide(choiceWindow);
    gtk_main();

    unlink(PIPE_PATH);
    return 1;

}
