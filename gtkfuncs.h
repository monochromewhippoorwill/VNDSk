#ifndef GTKFUNCS_H
#define GTKFUNCS_H

#include <gtk/gtk.h>

//Full definition in vndskinfo.h
struct vnHistory;
struct fullImage;

struct saveLoadButtons {
    char **labels;
    int currentPage;
};

extern struct saveLoadButtons *saveLoadButtonLabels;

extern int holdID;

void showText(struct vnHistory *history);
void showChoices(struct vnHistory *choices);

int isTyping(void);
void finishTyping(void);

void fileOpenButtonPressed(GtkWidget *button, gpointer data);
void resetButtonPressed(GtkWidget *button, gpointer data);
void saveButtonPressed(GtkWidget *button, gpointer data);
void loadButtonPressed(GtkWidget *button, gpointer data);
void historyButtonPressed(GtkWidget *button, gpointer data);
void quitButtonPressed(GtkWidget *button, gpointer data);
void instantTextSetter(GtkWidget *toggle, gpointer data);
void saveLoadButtonPager(struct saveLoadButtons *buttonLabels);
void historyCloseButtonPressed(GtkWidget *button, gpointer data);
void historyPageUpButtonClicked(GtkWidget *button, gpointer data);
void historyPageDownButtonClicked(GtkWidget *button, gpointer data);

void showImage(struct fullImage *outImage);

gboolean textAreaPressed(GtkWidget *fizz, GdkEventButton *buzz, gpointer fizzbuzz);
gboolean textAreaReleased(GtkWidget *dasher, GdkEventButton *dancer, gpointer prancer);
gboolean nextSaveLoadPageReleased (GtkWidget *button, GdkEventButton *clickTypeStruct, gpointer buttonStruct);
gboolean getKeyboard(GtkWidget *widget, GdkEventButton *event, gpointer data);
gboolean closeKeyboard(GtkWidget *widget, GdkEventFocus *event, gpointer data);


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
extern GtkWidget *fileResetButton;
extern GtkWidget *fileFolderButton;
extern GtkWidget *fileHistoryButton;
extern GtkWidget *quitButton;
extern GtkWidget *menuSaveButton;
extern GtkWidget *saveMenu;
extern GtkWidget *menuLoadButton;
extern GtkWidget *loadMenu;
extern GtkWidget *menuQuickSaveButton;
extern GtkWidget *menuQuickLoadButton;
extern GtkWidget *menuConfigButton;
extern GtkWidget *instantTextToggle;
extern GtkWidget *vnListWindow;
extern GtkWidget *vnListOptions;
extern GtkWidget *vnListPreviousPageButton;
extern GtkWidget *vnListNextPageButton;
extern GtkWidget *pictureImage;
extern GtkWidget *saveButton1;
extern GtkWidget *saveButton2;
extern GtkWidget *saveButton3;
extern GtkWidget *saveButton4;
extern GtkWidget *saveButton5;
extern GtkWidget *saveButtonNext;
extern GtkWidget *saveButtonPrevious;
extern GtkWidget *loadButton1;
extern GtkWidget *loadButton2;
extern GtkWidget *loadButton3;
extern GtkWidget *loadButton4;
extern GtkWidget *loadButton5;
extern GtkWidget *loadButtonNext;
extern GtkWidget *loadButtonPrevious;
extern GtkWidget *saveEntryWindow;
extern GtkWidget *saveLabelEntry;
extern GtkWidget *areYouSureWindow;
extern GtkWidget *areYouSureMessage;
extern GtkWidget *historyWindow;
extern GtkWidget *historyScroll;
extern GtkWidget *historyCloseButton;
extern GtkWidget *historyTextView;
extern GtkWidget *historyPageDownButton;
extern GtkWidget *historyPageUpButton;

#endif
