#ifndef GTKFUNCS_H
#define GTKFUNCS_H

#include <gtk/gtk.h>

//Full definition in vndskinfo.h
struct vnHistory;
struct fullImage;

void showText(struct vnHistory *history);
void showChoices(struct vnHistory *choices);

int isTyping(void);
void finishTyping(void);

void fileOpenButtonPressed(GtkWidget *button, gpointer data);
void resetButtonPressed(GtkWidget *button, gpointer data);

void showImage(struct fullImage *outImage);

gboolean textAreaPressed(GtkWidget *fizz, GdkEventButton *buzz, gpointer fizzbuzz);

extern GtkWidget *topMenu;
extern GtkWidget *mainWindow;
extern GtkWidget *pictureBoxTap;
extern GtkWidget *pictureBox;
extern GtkWidget *textBox;
extern GtkWidget *textLabel;
extern GtkWidget *choiceWindow;
extern GtkWidget *choiceBox;
extern GtkWidget *menuFileButton;
extern GtkWidget *fileOpenButton;
extern GtkWidget *fileSpecificButton;
extern GtkWidget *fileResetButton;
extern GtkWidget *fileFolderButton;
extern GtkWidget *fileSaveButton;
extern GtkWidget *menuSaveButton;
extern GtkWidget *saveMenu;
extern GtkWidget *menuLoadButton;
extern GtkWidget *loadMenu;
extern GtkWidget *menuQuickSaveButton;
extern GtkWidget *menuQuickLoadButton;
extern GtkWidget *menuConfigButton;
extern GtkWidget *vnListWindow;
extern GtkWidget *vnListOptions;
extern GtkWidget *vnListPreviousPageButton;
extern GtkWidget *vnListNextPageButton;
extern GtkWidget *pictureImage;

#endif
