#include <gtk/gtk.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <glib.h>
#include "vndskinfo.h"
#include "gtkfuncs.h"
#include "var.h"
#include "config.h"
#include "bridge.h"

struct typing {
    GtkLabel *label;
    const char *line;
    const char *position;
    char *currentText;
    char *textPosition;
    guint id;
};

struct fullHistory {
    char *text;
    char *lastLine;
};

struct saveLoadButtons *saveLoadButtonLabels;

int holdID = 0;

static struct typing typingCurrent;

static int nameCount = 0;

static char *novelNames[256];

static void novelSelector(GtkWidget *button, gpointer novelNumber);

static void previousPager(GtkWidget *previous, gpointer page);

static int compareStrings(const void *p2str1, const void *p2str2) {
    const char *str1 = *(const char **)p2str1;
    const char *str2 = *(const char **)p2str2;
    return strcmp(str1, str2);
}

int isTyping(void) {
    return typingCurrent.id != 0;
}

void finishTyping(void) {
    if (!isTyping()) {
        return;
    }
    g_source_remove(typingCurrent.id);
    typingCurrent.id = 0;
    strcpy(typingCurrent.textPosition, typingCurrent.position);
    gtk_label_set_text(GTK_LABEL(typingCurrent.label), typingCurrent.currentText);
    g_free(typingCurrent.currentText);
    typingCurrent.currentText = NULL;
    typingCurrent.textPosition = NULL;
}

static gboolean typingTick(gpointer data) {
    struct typing *typ = data;
    g_utf8_strncpy(typ->textPosition, typ->position, 1);
    typ->textPosition = g_utf8_next_char(typ->textPosition);
    gtk_label_set_text(GTK_LABEL(typ->label), typ->currentText);
    typ->position = g_utf8_next_char(typ->position);
    if (*typ->position == '\0') {
        typ->id = 0;
        g_free(typ->currentText);
        typ->currentText = NULL;
        typ->textPosition = NULL;
        runScript(FALSE);
        return FALSE;
    }
    return TRUE;
}

static struct fullHistory *makeHistory(struct vnHistory *history) {
    struct fullHistory *outputHistory = malloc(sizeof(struct fullHistory));
    if (!outputHistory) {
        perror("Funky RAM stuff, makeHistory initialize output");
        return NULL;
    }
    outputHistory->text = strdup("");
    if (!outputHistory->text) {
        free(outputHistory);
        perror("Funky RAM stuff, makeHistory initialize output");
        return NULL;
    }
    outputHistory->lastLine = outputHistory->text;
    int i = 0;
    int len = 0;
    while (i < history->count) {
        size_t new_len = len + strlen(history->lines[i]) + 2;
        char *temp = realloc(outputHistory->text, new_len * sizeof(char));
        if (!temp) {
            free(outputHistory->text);
            free(outputHistory);
            perror("Funky RAM stuff, makeHistory adding to output");
            return NULL;
        }
        outputHistory->text = temp;
        if (i != 0) {
            strcat(outputHistory->text, "\n");
        }
        strcat(outputHistory->text, history->lines[i]);
        if (i == 0) {
            len -= 1;
            new_len -= 1;
        }
        outputHistory->lastLine = outputHistory->text + len + 1;
        len = new_len - 1;
        i++;
    }
    return outputHistory;
}

void showText(struct vnHistory *history) {
    //I can't think of any scenario where this could happen, but just in case
    finishTyping();

    struct vnHistory newHistory;
    newHistory.capacity = 50;
    if (history->count < 50) {
        newHistory.lines = history->lines;
        newHistory.count = history->count;
    } else {
        newHistory.lines = history->lines + (history->count - 50);
        newHistory.count = 50;
    }
    struct fullHistory *historyTestText = makeHistory(&newHistory);
    if (!historyTestText) {
        return;
    }
    GtkAllocation textSize;
    gtk_widget_get_allocation(textLabel, &textSize);
    PangoLayout *testText = gtk_widget_create_pango_layout(textLabel, historyTestText->text);
    pango_layout_set_width(testText, textSize.width * PANGO_SCALE);
    pango_layout_set_wrap(testText, PANGO_WRAP_WORD);
    int testTextHeight;
    pango_layout_get_pixel_size(testText, NULL, &testTextHeight);

    char *finalText;
    char *startingLine;
    if (testTextHeight > textSize.height) {
        int testTextLineCount = pango_layout_get_line_count(testText);
        int testPixelsPerLine = testTextHeight / testTextLineCount;
        int testLinesAllowed = textSize.height / testPixelsPerLine;
        int testExcessRows = testTextLineCount - testLinesAllowed;
        PangoLayoutLine *startRow = pango_layout_get_line_readonly(testText, testExcessRows);
        startingLine = historyTestText->text + startRow->start_index;
        while (strchr(startingLine, '\a')) {
            startingLine = strchr(startingLine, '\a');
            startingLine++;
            if (startingLine[0] == '\n') {
                startingLine++;
            }
        }
        if (historyTestText->lastLine < startingLine) {
            finalText = g_strdup("");
        } else {
            historyTestText->lastLine[0] = '\0';
            finalText = g_strdup(startingLine);
        }
    } else {
        startingLine = historyTestText->text;
        while (strchr(startingLine, '\a')) {
            startingLine = strchr(startingLine, '\a');
            startingLine++;
            if (startingLine[0] == '\n') {
                startingLine++;
            }
        }
        historyTestText->lastLine[0] = '\0';
        finalText = g_strdup(startingLine);
    }
    free(historyTestText->text);
    free(historyTestText);
    g_object_unref(testText);

    typingCurrent.label = GTK_LABEL(textLabel);
    typingCurrent.line = history->lines[history->count - 1];
    typingCurrent.position = typingCurrent.line;
    size_t prefixLen = strlen(finalText);
    finalText = g_realloc(finalText, prefixLen + strlen(typingCurrent.line) + 1);
    typingCurrent.currentText = finalText;
    typingCurrent.textPosition = finalText + prefixLen;
    gtk_label_set_text(typingCurrent.label, finalText);
    if (*typingCurrent.line == '\0' || *typingCurrent.line == '\a') {
        g_free(finalText);
        typingCurrent.currentText = NULL;
        typingCurrent.textPosition = NULL;
        return;
    }
    if (holdID || configInstantTextOn) {
        strcpy(typingCurrent.textPosition, typingCurrent.position);
        gtk_label_set_text(GTK_LABEL(typingCurrent.label), typingCurrent.currentText);
        g_free(typingCurrent.currentText);
        typingCurrent.currentText = NULL;
        typingCurrent.textPosition = NULL;
        return;
    }
    typingCurrent.id = g_timeout_add(30, typingTick, &typingCurrent);
}

void instantTextSetter(GtkWidget *toggle, gpointer data) {
    (void)data;
    if (holdID) {
        g_source_remove(holdID);
        holdID = 0;
    }
    configInstantTextOn = gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(toggle));
    if (configInstantTextOn) {
        gtk_menu_item_set_label(GTK_MENU_ITEM(toggle), "Instant Text ON");
    } else {
        gtk_menu_item_set_label(GTK_MENU_ITEM(toggle), "Instant Text OFF");
    }
    return;
}

static void destroyChoice(GtkWidget *choice, gpointer data) {
    (void)data;
    gtk_widget_destroy(choice);
}

static void choiceSelector(GtkWidget *choice, gpointer data) {
    (void)choice;
    int number = GPOINTER_TO_INT(data);
    char option[5];
    snprintf(option, sizeof(option), "%d", number);
    varSet("selected", option, novelState->local);
    gtk_widget_hide(choiceWindow);
    gtk_widget_show(textBox);
    fprintf(stderr, "picked %d\n", number);
    runScript(FALSE);
}

void showChoices(struct vnHistory *choices) {
    gtk_container_foreach(GTK_CONTAINER(choiceBox), destroyChoice, NULL);

    if (!choices->lines) {
        fprintf(stderr, "No choices in Choice line\n");
        return;
    }
    int i = 0;
    GtkStyle *currentStyle = gtk_widget_get_style(textLabel);
    while (i < choices->count) {
        GtkWidget *buttonChoice = gtk_button_new_with_label(choices->lines[i]);
        GtkWidget *buttonLabel = gtk_bin_get_child(GTK_BIN(buttonChoice));
        gtk_label_set_line_wrap(GTK_LABEL(buttonLabel), TRUE);
        gtk_widget_modify_font(buttonLabel, currentStyle->font_desc);
        int choiceWidth;
        gtk_widget_get_size_request(choiceWindow, &choiceWidth, NULL);
        choiceWidth = abs(choiceWidth - 80);
        gtk_widget_set_size_request(buttonLabel, choiceWidth, -1);
        gtk_box_pack_start(GTK_BOX(choiceBox), buttonChoice, FALSE, FALSE, 3);
        g_signal_connect(buttonChoice, "clicked", G_CALLBACK(choiceSelector), GINT_TO_POINTER(i + 1));
        i++;
    }
    gtk_widget_hide(textBox);
    gtk_widget_show_all(choiceWindow);
}

gboolean textAreaHeld(gpointer data) {
    (void)data;
    runScript(TRUE);
    if (pauseInt == 3) {
        holdID = 0;
        return FALSE;
    }
    return TRUE;
}

gboolean textAreaPressed(GtkWidget *fizz, GdkEventButton *buzz, gpointer fizzbuzz) {
    (void)fizz;
    (void)fizzbuzz;
//    char str[2];
//    snprintf(str, sizeof(str), "%d", buzz->button);
//    addToHistory(str, novelState->history);
    if (!novelState || !novelState->script) {
        fprintf(stderr, "fizzbuzz\n");
        return FALSE;
    }
    if (holdID) {
        g_source_remove(holdID);
        holdID = 0;
    }
    if (buzz->button == 1 && buzz->type == GDK_BUTTON_PRESS) {
        runScript(TRUE);
    } else if ((buzz->button == 3 || buzz->button == 9) && !holdID) {
        holdID = g_timeout_add(150, textAreaHeld, NULL);
    }
    return TRUE;
}

gboolean textAreaReleased(GtkWidget *dasher, GdkEventButton *dancer, gpointer prancer) {
    (void)dasher;
    (void)prancer;
    if ((dancer->button == 3) && dancer->type == GDK_BUTTON_RELEASE && holdID) {
//        char str[2];
//        snprintf(str, sizeof(str), "%d", dancer->button);
//        addToHistory(str, novelState->history);
//        runScript(TRUE);
        g_source_remove(holdID);
        holdID = 0;
    }
    return TRUE;
}

void showImage(struct fullImage *outImage) {
    int i = 0;
    if (outImage->imageScale == 0) {
        if (!configImageToggledOff) {
            fprintf(stderr, "Can't have a foreground without any backgrounds, silly.\n");
        }
        return;
    }
    GError *error = NULL;
    GdkPixbuf *unifiedImage = NULL;
    while (i < outImage->count) {
        if (i == 0) {
            if (outImage->imageList[i].imagePath) {
                unifiedImage = gdk_pixbuf_new_from_file(outImage->imageList[i].imagePath, &error);
                if (error) {
                    g_printerr("Error loading image: %s\n", error->message);
                    g_error_free(error);
                    error = NULL;
                    unifiedImage = gdk_pixbuf_new(GDK_COLORSPACE_RGB, TRUE, 8, outImage->baseWidth, outImage->baseHeight);
                    if (!unifiedImage) {
                        fprintf(stderr, "Funky RAM stuf while making image\n");
                        return;
                    }
                    gdk_pixbuf_fill(unifiedImage, 0xffffffff);
                }
            } else {
                unifiedImage = gdk_pixbuf_new(GDK_COLORSPACE_RGB, TRUE, 8, outImage->baseWidth, outImage->baseHeight);
                if (!unifiedImage) {
                    fprintf(stderr, "Funky RAM stuf while making image\n");
                    return;
                }
                gdk_pixbuf_fill(unifiedImage, 0xffffffff);
            }
        } else {
            if (!outImage->imageList[i].imagePath) {
                i++;
                continue;
            }
            GdkPixbuf *sprite = gdk_pixbuf_new_from_file(outImage->imageList[i].imagePath, &error);
            if (error) {
                g_printerr("Error loading sprite: %s\n", error->message);
                g_error_free(error);
                error = NULL;
            } else {
                int spriteWidth = gdk_pixbuf_get_width(sprite);
                int spriteHeight = gdk_pixbuf_get_height(sprite);
                int fullWidth = gdk_pixbuf_get_width(unifiedImage);
                int fullHeight = gdk_pixbuf_get_height(unifiedImage);
                int xPosScale = lround(outImage->imageList[i].xPos * (fullWidth / 256.0));
                int yPosScale = lround(outImage->imageList[i].yPos * (fullHeight / 192.0));
                int startX = MAX(0, xPosScale);
                int startY = MAX(0, yPosScale);
                int internalLength = MIN(xPosScale + spriteWidth - startX, fullWidth - startX);
                int internalHeight = MIN(yPosScale + spriteHeight - startY, fullHeight - startY);
                if (internalLength <= 0 || internalHeight <= 0) {
                    g_object_unref(sprite);
                    i++;
                    continue;
                }
                gdk_pixbuf_composite(sprite, unifiedImage, startX, startY, internalLength, internalHeight, xPosScale, yPosScale, 1.0, 1.0, GDK_INTERP_NEAREST, 255);
                g_object_unref(sprite);
            }
        }
        i++;
    }
    if (!unifiedImage) {
        fprintf(stderr, "Error loading Image\n");
        gtk_image_clear(GTK_IMAGE(pictureImage));
        return;
    }
    GdkPixbuf *scaledImage;
    if (outImage->imageScale > -1) {
        if (outImage->imageScale == lroundf(outImage->imageScale)) {
            scaledImage = gdk_pixbuf_scale_simple(unifiedImage, lroundf(outImage->baseWidth * outImage->imageScale), lroundf(outImage->baseHeight * outImage->imageScale), GDK_INTERP_NEAREST);
        } else {
            scaledImage = gdk_pixbuf_scale_simple(unifiedImage, lroundf(outImage->baseWidth * outImage->imageScale), lroundf(outImage->baseHeight * outImage->imageScale), GDK_INTERP_BILINEAR);
        }
    } else {
        scaledImage = gdk_pixbuf_scale_simple(unifiedImage, lroundf(outImage->baseWidth / (- outImage->imageScale)), lroundf(outImage->baseHeight / (- outImage->imageScale)), GDK_INTERP_NEAREST);
    }
    if (!scaledImage) {
        fprintf(stderr, "Nothing to show.\n");
        gtk_image_clear(GTK_IMAGE(pictureImage));
        return;
    }
    gtk_image_set_from_pixbuf(GTK_IMAGE(pictureImage), scaledImage);
    g_object_unref(scaledImage);
    g_object_unref(unifiedImage);
    //I want to eventually add a way for the image to fade in ala OnScripter, but nothing for now. It would have to check to see if it's *just* a background, then fade in based on the xPos of the bg.
    return;
}

static void nextPager(GtkWidget *next, gpointer page) {
    (void)next;
    gtk_container_foreach(GTK_CONTAINER(vnListOptions), destroyChoice, NULL);
    int newPage = GPOINTER_TO_INT(page) + 1;
    int i = (newPage) * 4;
    bool morePages = FALSE;
    while (i < nameCount) {
        if (i < (newPage + 1) * 4) {
            GtkWidget *novelChoiceButton = gtk_button_new_with_label(novelNames[i]);
            GtkWidget *novelButtonLabel = gtk_bin_get_child(GTK_BIN(novelChoiceButton));
            gtk_label_set_line_wrap(GTK_LABEL(novelButtonLabel), TRUE);
            gtk_box_pack_start(GTK_BOX(vnListOptions), novelChoiceButton, FALSE, FALSE, 3);
            g_signal_connect(novelChoiceButton, "clicked", G_CALLBACK(novelSelector), GINT_TO_POINTER(i));
            i++;
        } else {
            morePages = TRUE;
            break;
        }
    }
    g_signal_handlers_disconnect_matched(vnListNextPageButton, G_SIGNAL_MATCH_DATA, 0, 0, NULL, NULL, page);
    g_signal_handlers_disconnect_matched(vnListPreviousPageButton, G_SIGNAL_MATCH_DATA, 0, 0, NULL, NULL, page);
    g_signal_connect(vnListPreviousPageButton, "clicked", G_CALLBACK(previousPager), GINT_TO_POINTER(newPage));
    gtk_widget_set_sensitive(GTK_WIDGET(vnListPreviousPageButton), TRUE);
    if (morePages) {
        g_signal_connect(vnListNextPageButton, "clicked", G_CALLBACK(nextPager), GINT_TO_POINTER(newPage));
    } else {
        gtk_widget_set_sensitive(GTK_WIDGET(vnListNextPageButton), FALSE);
    }
    gtk_widget_show_all(vnListOptions);
    return;
}

static void previousPager(GtkWidget *previous, gpointer page) {
    (void)previous;
    gtk_container_foreach(GTK_CONTAINER(vnListOptions), destroyChoice, NULL);
    int newPage = GPOINTER_TO_INT(page) - 1;
    int i = (newPage) * 4;
    bool morePages = (i != 0);
    while (i < (newPage + 1) * 4) {
        GtkWidget *novelChoiceButton = gtk_button_new_with_label(novelNames[i]);
        GtkWidget *novelButtonLabel = gtk_bin_get_child(GTK_BIN(novelChoiceButton));
        gtk_label_set_line_wrap(GTK_LABEL(novelButtonLabel), TRUE);
        gtk_box_pack_start(GTK_BOX(vnListOptions), novelChoiceButton, FALSE, FALSE, 3);
        g_signal_connect(novelChoiceButton, "clicked", G_CALLBACK(novelSelector), GINT_TO_POINTER(i));
        i++;
    }
    g_signal_handlers_disconnect_matched(vnListNextPageButton, G_SIGNAL_MATCH_DATA, 0, 0, NULL, NULL, page);
    g_signal_handlers_disconnect_matched(vnListPreviousPageButton, G_SIGNAL_MATCH_DATA, 0, 0, NULL, NULL, page);
    g_signal_connect(vnListNextPageButton, "clicked", G_CALLBACK(nextPager), GINT_TO_POINTER(newPage));
    gtk_widget_set_sensitive(GTK_WIDGET(vnListNextPageButton), TRUE);
    if (morePages) {
        g_signal_connect(vnListPreviousPageButton, "clicked", G_CALLBACK(previousPager), GINT_TO_POINTER(newPage));
    } else {
        gtk_widget_set_sensitive(GTK_WIDGET(vnListPreviousPageButton), FALSE);
    }
    gtk_widget_show_all(vnListOptions);
    return;
}

static void novelSelector(GtkWidget *button, gpointer novelNumber) {
    (void)button;
    g_signal_handlers_disconnect_matched(GTK_WIDGET(vnListNextPageButton), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(nextPager), NULL);
    g_signal_handlers_disconnect_matched(GTK_WIDGET(vnListPreviousPageButton), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(previousPager), NULL);
    gtk_widget_set_sensitive(GTK_WIDGET(vnListNextPageButton), FALSE);
    gtk_widget_set_sensitive(GTK_WIDGET(vnListPreviousPageButton), FALSE);
    gtk_container_foreach(GTK_CONTAINER(vnListOptions), destroyChoice, NULL);
    gtk_widget_hide(vnListWindow);

    int novelIndex = GPOINTER_TO_INT(novelNumber);
    size_t novelBuffer = strlen("./novel/");
    const char *novelName = novelNames[novelIndex];
    char novelNamePath[novelBuffer + strlen(novelName) + 2];
    snprintf(novelNamePath, sizeof(novelNamePath), "./novel/%s/", novelName);
    initNovel(novelNamePath);
    while (nameCount) {
        nameCount--;
        free(novelNames[nameCount]);
    }
    return;
}

void fileOpenButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    if (holdID) {
        g_source_remove(holdID);
        holdID = 0;
    }
    while (nameCount) {
        nameCount--;
        free(novelNames[nameCount]);
    }
    g_signal_handlers_disconnect_matched(GTK_WIDGET(vnListNextPageButton), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(nextPager), NULL);
    g_signal_handlers_disconnect_matched(GTK_WIDGET(vnListPreviousPageButton), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(previousPager), NULL);
    gtk_container_foreach(GTK_CONTAINER(vnListOptions), destroyChoice, NULL);
    GDir *novels = g_dir_open("./novel/", 0, NULL);
    if (novels) {
        const gchar *novelName = g_dir_read_name(novels);
        size_t novelBuffer = strlen("./novel/");
        while (novelName) {
            char novelNamePath[novelBuffer + strlen(novelName) + 1];
            snprintf(novelNamePath, sizeof(novelNamePath), "./novel/%s", novelName);
            if(g_file_test(novelNamePath, G_FILE_TEST_IS_DIR) && nameCount < 256) {
                novelNames[nameCount] = strdup(novelName);
                nameCount++;
            }
            novelName = g_dir_read_name(novels);
        }
        g_dir_close(novels);
    }
    if (nameCount > 1) {
        qsort(novelNames, nameCount, sizeof(char *), compareStrings);
    }
    gtk_widget_set_sensitive(GTK_WIDGET(vnListNextPageButton), FALSE);
    gtk_widget_set_sensitive(GTK_WIDGET(vnListPreviousPageButton), FALSE);
    if (nameCount > 0) {
        int i = 0;
        while (i < nameCount) {
            if (i < 4) {
                GtkWidget *novelChoiceButton = gtk_button_new_with_label(novelNames[i]);
                GtkWidget *novelButtonLabel = gtk_bin_get_child(GTK_BIN(novelChoiceButton));
                gtk_label_set_line_wrap(GTK_LABEL(novelButtonLabel), TRUE);
                gtk_box_pack_start(GTK_BOX(vnListOptions), novelChoiceButton, FALSE, FALSE, 3);
                g_signal_connect(novelChoiceButton, "clicked", G_CALLBACK(novelSelector), GINT_TO_POINTER(i));
                i++;
            } else {
                gtk_widget_set_sensitive(GTK_WIDGET(vnListNextPageButton), TRUE);
                g_signal_connect(vnListNextPageButton, "clicked", G_CALLBACK(nextPager), GINT_TO_POINTER(0));
                break;
            }
        }
    } else {
        GtkWidget *noNovelLabel = gtk_label_new("I tried to think of a clever reference to a VN here regarding something empty, but couldn't think of any. If you have any suggestions, please email me at monochromewhippoorwill@gmail.com. Anyway, you don't have any VNs in the ./novel/ folder.");
        gtk_label_set_line_wrap(GTK_LABEL(noNovelLabel), TRUE);
        gtk_box_pack_start(GTK_BOX(vnListOptions), noNovelLabel, FALSE, FALSE, 3);
    }
    gtk_widget_show_all(vnListWindow);
}

void resetButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    if (holdID) {
        g_source_remove(holdID);
        holdID = 0;
    }
    if (!novelState) {
        fprintf(stderr, "Nothing to Reset\n");
        return;
    }
    char *novelPath = strdup(novelState->novelPath);
    if (!novelPath) {
        perror("Funky RAM stuff resetting Novel");
        return;
    }
    initNovel(novelPath);
    free(novelPath);
    return;
}

static gboolean reallyObnoxiousScrollerFunction(gpointer data) {
    (void)data;
    GtkTextMark *mark = gtk_text_buffer_get_insert(gtk_text_view_get_buffer(GTK_TEXT_VIEW(historyTextView)));
    gtk_text_view_scroll_to_mark(GTK_TEXT_VIEW(historyTextView), mark, 0.0, FALSE, 0.0, 0.0);
    return FALSE; // FALSE removes the idle handler so it only runs once
}

void historyButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;

    if (!novelState) {
        return;
    }

    finishTyping();

    struct vnHistory newHistory;
    newHistory.capacity = novelState->history->capacity;
    newHistory.lines = novelState->history->lines;
    newHistory.count = novelState->history->count;
    struct fullHistory *historyTestText = makeHistory(&newHistory);
    if (!historyTestText) {
        return;
    }
    char *isAlarm = historyTestText->text;
    while (isAlarm) {
        isAlarm = strchr(isAlarm, '\a');
        if (isAlarm) {
            isAlarm[0] = ' ';
        }
    }
    GtkTextBuffer *historyBuffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(historyTextView));
    gtk_text_buffer_set_text(historyBuffer, historyTestText->text, -1);
    free(historyTestText->text);
    free(historyTestText);
    GtkTextIter bottomOfTheBarrel;
    gtk_text_buffer_get_end_iter(historyBuffer, &bottomOfTheBarrel);
    gtk_text_buffer_place_cursor(historyBuffer, &bottomOfTheBarrel);
    gtk_widget_set_size_request(historyScroll, largeWidgetSize, (largeWidgetSize * 3) / 4);
    gtk_widget_show_all(historyWindow);
    g_idle_add_full(G_PRIORITY_LOW, reallyObnoxiousScrollerFunction, NULL, NULL);
    return;
}

void historyCloseButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    gtk_widget_hide(historyWindow);
    return;
}

void saveButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    if (holdID) {
        g_source_remove(holdID);
        holdID = 0;
    }
    if (!novelState) {
        return;
    }
    int buttonNum = GPOINTER_TO_INT(data);
    if (!buttonNum) {
        saveMaker(0, novelState, "");
        return;
    }

    finishTyping();

    if (saveLoadButtonLabels->labels[buttonNum - 1][0] != '\0') {
        gtk_window_set_transient_for(GTK_WINDOW(areYouSureWindow), GTK_WINDOW(mainWindow));
        gtk_label_set_text(GTK_LABEL(areYouSureMessage), "Are you sure you want to overwrite this save file?");
        gtk_widget_show_all(areYouSureWindow);
        if(gtk_dialog_run(GTK_DIALOG(areYouSureWindow)) != -8) {
            gtk_widget_hide(areYouSureWindow);
            return;
        }
        gtk_widget_hide(areYouSureWindow);
    }

    int charsRead = 0;
    sscanf(saveLoadButtonLabels->labels[buttonNum - 1], "%*4d-%*2d-%*2d %*2d:%*2d:%*2d%n", &charsRead);
    if((charsRead == 19 && saveLoadButtonLabels->labels[buttonNum - 1][19] == '\0') || saveLoadButtonLabels->labels[buttonNum - 1][0] == '\0') {
        gtk_entry_set_text(GTK_ENTRY(saveLabelEntry), "");
    } else {
        gtk_entry_set_text(GTK_ENTRY(saveLabelEntry), saveLoadButtonLabels->labels[buttonNum - 1]);
    }

    gtk_window_set_transient_for(GTK_WINDOW(saveEntryWindow), GTK_WINDOW(mainWindow));
    gtk_widget_show_all(saveEntryWindow);
    if (gtk_dialog_run(GTK_DIALOG(saveEntryWindow)) != -3) {
        gtk_widget_hide(saveEntryWindow);
        #ifdef KINDLE_BUILD
        system("lipc-set-prop -s com.lab126.keyboard close com.github.monochromewhippoorwill.vndsk");
        #endif
        if (saveLoadButtonLabels->labels[buttonNum - 1][0] == '\0') {
            time_t now = time(NULL);
            struct tm *local = localtime(&now);
            char timeBuffer[24];

            strftime(timeBuffer, sizeof(timeBuffer), "%Y-%m-%d %H:%M:%S", local);
            saveMaker(buttonNum, novelState, timeBuffer);
            char *tempLabel = strdup(timeBuffer);
            if(!tempLabel) {
                return; //(i.e. Just make the label empty)
            }
            free(saveLoadButtonLabels->labels[buttonNum - 1]);
            saveLoadButtonLabels->labels[buttonNum - 1] = tempLabel;
            saveLoadButtonPager(saveLoadButtonLabels);
            return;
        } else {
            saveMaker(buttonNum, novelState, saveLoadButtonLabels->labels[buttonNum - 1]);
            return;
        }
    }
    gtk_widget_hide(saveEntryWindow);
    #ifdef KINDLE_BUILD
    system("lipc-set-prop -s com.lab126.keyboard close com.github.monochromewhippoorwill.vndsk");
    #endif
    char *saveLabel = strdup(gtk_entry_get_text(GTK_ENTRY(saveLabelEntry)));
    if (!saveLabel) {
        saveMaker(buttonNum, novelState, saveLoadButtonLabels->labels[buttonNum - 1]); //i.e. Don't change it.'
        return;
    }
    if (saveLabel[0] == '\0') {
        free(saveLabel);
        time_t now = time(NULL);
        struct tm *local = localtime(&now);
        char timeBuffer[24];

        strftime(timeBuffer, sizeof(timeBuffer), "%Y-%m-%d %H:%M:%S", local);
        saveMaker(buttonNum, novelState, timeBuffer);
        char *tempLabel = strdup(timeBuffer);
        if(!tempLabel) {
            return; //(i.e. Just make the label empty)
        }
        free(saveLoadButtonLabels->labels[buttonNum - 1]);
        saveLoadButtonLabels->labels[buttonNum - 1] = tempLabel;
        saveLoadButtonPager(saveLoadButtonLabels);
        return;
    }
    saveMaker(buttonNum, novelState, saveLabel);
    free(saveLoadButtonLabels->labels[buttonNum - 1]);
    saveLoadButtonLabels->labels[buttonNum - 1] = saveLabel;
    saveLoadButtonPager(saveLoadButtonLabels);
    return;
}

void quitButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;

    if (holdID) {
        g_source_remove(holdID);
        holdID = 0;
    }

    finishTyping();
    gtk_window_set_transient_for(GTK_WINDOW(areYouSureWindow), GTK_WINDOW(mainWindow));
    gtk_label_set_text(GTK_LABEL(areYouSureMessage), "Are you sure you want to quit?");
    gtk_widget_show_all(areYouSureWindow);
    if(gtk_dialog_run(GTK_DIALOG(areYouSureWindow)) != -8) {
        gtk_widget_hide(areYouSureWindow);
        return;
    }
    gtk_widget_hide(areYouSureWindow);
    gtk_widget_hide(mainWindow);
    gtk_main_quit();
}

void loadButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    if (!novelState) {
        return;
    }
    if (holdID) {
        g_source_remove(holdID);
        holdID = 0;
    }
    int buttonNum = GPOINTER_TO_INT(data);
    if (!buttonNum) {
        saveLoader(0, novelState);
        return;
    }
    saveLoader(buttonNum, novelState);
    return;
}

void historyPageUpButtonClicked(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    GtkAdjustment *whatTheWindowLooksLike = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(historyScroll));
    gtk_adjustment_set_value(whatTheWindowLooksLike, MAX(whatTheWindowLooksLike->lower, whatTheWindowLooksLike->value - whatTheWindowLooksLike->page_size));
    return;
}

void historyPageDownButtonClicked(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    GtkAdjustment *whatTheWindowLooksLike = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(historyScroll));
    gtk_adjustment_set_value(whatTheWindowLooksLike, MIN(whatTheWindowLooksLike->upper - whatTheWindowLooksLike->page_size, whatTheWindowLooksLike->value + whatTheWindowLooksLike->page_size));
    return;
}

void moreConfigButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;

    if (holdID) {
        g_source_remove(holdID);
        holdID = 0;
    }

    finishTyping();
    gtk_widget_show_all(configWindow);
    return;
}

void exitConfigButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    gtk_widget_hide(configWindow);
    return;
}

void startUpConfigButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    gtk_widget_hide(configWindow);
    gtk_widget_show_all(startUpConfigWindow);
    return;
}

void soundConfigButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    gtk_widget_hide(configWindow);
    gtk_widget_show_all(soundConfigWindow);
    return;
}

void imageConfigButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    gtk_widget_hide(configWindow);
    gtk_widget_show_all(imageConfigWindow);
    return;
}

void fontConfigButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    gtk_widget_hide(configWindow);
    gtk_widget_show_all(fontConfigWindow);
    return;
}

void fontListButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    gtk_widget_hide(fontConfigWindow);
    gtk_widget_show_all(fontListConfigWindow);
    return;
}

void fontChoiceButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    int fontNumber = GPOINTER_TO_INT(data);
    setFont(fontNumber);
    gtk_widget_hide(fontListConfigWindow);
    gtk_widget_show_all(fontConfigWindow);
    return;
}

void backToConfigMenu(GtkWidget *button, gpointer data) {
    (void)data;
    if (button == startupBackConfigButton) {
        gtk_widget_hide(startUpConfigWindow);
    } else if (button == soundBackConfigButton) {
        gtk_widget_hide(soundConfigWindow);
    } else if (button == imageBackConfigButton) {
        gtk_widget_hide(imageConfigWindow);
    } else if (button == fontBackConfigButton) {
        gtk_widget_hide(fontConfigWindow);
    } else if (button == fontListBackConfigButton) {
        gtk_widget_hide(fontListConfigWindow);
        gtk_widget_show_all(fontConfigWindow);
        return;
    }
    gtk_widget_show_all(configWindow);
    return;
}

void startupBluetoothButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    if (configStartUpSkip) {
        gtk_button_set_label(GTK_BUTTON(disableStartUpResetConfigButton), "Disable Startup Bluetooth Reset");
        gtk_widget_set_sensitive(BTTimeoutConfigButton, TRUE);
        configStartUpSkip = false;
    } else {
        gtk_widget_hide(startUpConfigWindow);
        gtk_window_set_transient_for(GTK_WINDOW(areYouSureWindow), GTK_WINDOW(mainWindow));
        gtk_label_set_text(GTK_LABEL(areYouSureMessage), "This option will cause VNDSk to skip extending the internal bluetooth timeout timer on the next startup. Be forewarned that this will probably cause bluetooth to disconnect while VNDSk is running. Please note that the Kindle-wide option also skips the startup sequence, but doesn't cause Bluetooth drops. Are you sure you want to disable this?");
        gtk_widget_show_all(areYouSureWindow);
        if(gtk_dialog_run(GTK_DIALOG(areYouSureWindow)) != -8) {
            gtk_widget_hide(areYouSureWindow);
            return;
        }
        gtk_widget_hide(areYouSureWindow);
        gtk_button_set_label(GTK_BUTTON(disableStartUpResetConfigButton), "Enable Startup Bluetooth Reset");
        gtk_widget_set_sensitive(BTTimeoutConfigButton, FALSE);
        configStartUpSkip = true;
    }
    return;
}

void bluetoothTimeoutButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    gtk_widget_hide(startUpConfigWindow);
    if (configStartupOverride) {
        gtk_window_set_transient_for(GTK_WINDOW(areYouSureWindow), GTK_WINDOW(mainWindow));
        gtk_label_set_text(GTK_LABEL(areYouSureMessage), "This option will reset your Kindle's idle bluetooth timeout timer to the original value once VNDSk closes, but will not affect VNDSk's internal BT timer. This will cause a delay and bluetooth flicker every time you start up VNDSk. Are you sure you want to revert the change? This can be changed later.");
        gtk_widget_show_all(areYouSureWindow);
        if(gtk_dialog_run(GTK_DIALOG(areYouSureWindow)) != -8) {
            gtk_widget_hide(areYouSureWindow);
            return;
        }
        gtk_widget_hide(areYouSureWindow);
        oldBTTimeout = configStartUpOriginalLen;
        setTimeout = true;
        gtk_button_set_label(GTK_BUTTON(BTTimeoutConfigButton), "Disable Bluetooth Timeout Kindle-Wide");
        gtk_widget_set_sensitive(disableStartUpResetConfigButton, TRUE);
        configStartupOverride = false;
    } else {
        gtk_window_set_transient_for(GTK_WINDOW(areYouSureWindow), GTK_WINDOW(mainWindow));
        gtk_label_set_text(GTK_LABEL(areYouSureMessage), "This option will increase your Kindle's idle bluetooth timeout timer from the default (usually 20 minutes) to about 24 hours. This will also skip VNDSk's startup delay and bluetooth flicker. This shouldn't affect your Kindle's ability to connect to bluetooth, but may cause increased battery usage from not manually disconnecting any device. Are you sure you want to enable this? This can be changed later.");
        gtk_widget_show_all(areYouSureWindow);
        if(gtk_dialog_run(GTK_DIALOG(areYouSureWindow)) != -8) {
            gtk_widget_hide(areYouSureWindow);
            return;
        }
        gtk_widget_hide(areYouSureWindow);
        if (setTimeout) {
            setTimeout = false;
        } else {
            int waitStat;
            GError *error = NULL;
            gchar *setCommand = g_strdup_printf("sqlite3 /var/local/appreg.db \"UPDATE properties SET value = CASE typeof(value) WHEN 'integer' THEN %d ELSE '%d' END WHERE handlerId='dcd' AND name='btfd.btpowersave.timeout';\"", 86420, 86420);
            if (!g_spawn_command_line_sync(setCommand, NULL, NULL, &waitStat, &error) || (!WIFEXITED(waitStat) || WEXITSTATUS(waitStat))) {
                gtk_widget_show_all(areYouSureWindow);
                gtk_label_set_text(GTK_LABEL(areYouSureMessage), "Updating BT Timer failed! Nothing has changed.");
                gtk_dialog_run(GTK_DIALOG(areYouSureWindow));
                gtk_widget_hide(areYouSureWindow);
                g_free(setCommand);
                if (error) {
                    fprintf(stderr, "Couldn't set new timeout number, failed command: %s\n", error->message);
                    g_error_free(error);
                    error = NULL;
                } else {
                    fprintf(stderr, "Couldn't set new timeout number, sqlite3 failed\n");
                }
                return;
            } else {
                g_spawn_command_line_sync("restart btmanagerd", NULL, NULL, NULL, NULL);
            }
            g_free(setCommand);
        }
        gtk_button_set_label(GTK_BUTTON(BTTimeoutConfigButton), "Enable Bluetooth Timeout Kindle-Wide");
        gtk_widget_set_sensitive(disableStartUpResetConfigButton, FALSE);
        configStartupOverride = true;
    }
    return;
}

void disableImageButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    gtk_widget_hide(imageConfigWindow);
    if (configImageToggledOff) {
        configImageToggledOff = FALSE;
        gtk_button_set_label(GTK_BUTTON(disableImageConfigButton), "Disable Image");
        if (novelState) {
            novelState->currentImage->imageScale = imageBox(novelState->currentImage->baseWidth, novelState->currentImage->baseHeight);
            showImage(novelState->currentImage);
        }
    } else {
        configImageToggledOff = TRUE;
        gtk_button_set_label(GTK_BUTTON(disableImageConfigButton), "Enable Image");
        if (novelState) {
            novelState->currentImage->imageScale = imageBox(0, 0);
            gtk_image_clear(GTK_IMAGE(pictureImage));
        }
    }
    return;
}

void fillImageTogglePressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    if (configImageForceLarge) {
        configImageForceLarge = FALSE;
        gtk_button_set_label(GTK_BUTTON(fillImageConfigButton), "Image Size: Automatic");
    } else {
        configImageForceLarge = TRUE;
        gtk_button_set_label(GTK_BUTTON(fillImageConfigButton), "Image Size: Large");
    }
    gtk_widget_hide(imageConfigWindow);
    if (novelState && !configImageToggledOff) {
        novelState->currentImage->imageScale = imageBox(novelState->currentImage->baseWidth, novelState->currentImage->baseHeight);
        showImage(novelState->currentImage);
    }
    return;
}

void fillTextTogglePressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    if (configTextForcetoImage) {
        configTextForcetoImage = FALSE;
        gtk_button_set_label(GTK_BUTTON(fillTextConfigButton), "Text Box: Large");
    } else {
        configTextForcetoImage = TRUE;
        gtk_button_set_label(GTK_BUTTON(fillTextConfigButton), "Text Box: Fit Image");
    }
    gtk_widget_hide(imageConfigWindow);
    if (novelState && !configImageToggledOff) {
        novelState->currentImage->imageScale = imageBox(novelState->currentImage->baseWidth, novelState->currentImage->baseHeight);
        showImage(novelState->currentImage);
    } else if (novelState && configImageToggledOff) {
        novelState->currentImage->imageScale = imageBox(0, 0);
    }
    return;
}

void soundConfigTogglePressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;
    if (configSoundToggledOff) {
        configSoundToggledOff = FALSE;
        gtk_menu_item_set_label(GTK_MENU_ITEM(disableSoundConfigButton), "Sound ON");
    } else {
        configSoundToggledOff = TRUE;
        gtk_menu_item_set_label(GTK_MENU_ITEM(disableSoundConfigButton), "Sound OFF");
    }
    return;
}

void musicVolumeButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;

    gtk_widget_hide(soundConfigWindow);
    char currentVolumeAmount[5];
    snprintf(currentVolumeAmount, sizeof(currentVolumeAmount), "%d", configMusicVolume);
    gtk_entry_set_text(GTK_ENTRY(numberLabelEntry), currentVolumeAmount);
    gtk_window_set_transient_for(GTK_WINDOW(numberEntryWindow), GTK_WINDOW(mainWindow));
    gtk_widget_show_all(numberEntryWindow);
    if (gtk_dialog_run(GTK_DIALOG(numberEntryWindow)) != -3) {
        gtk_widget_hide(numberEntryWindow);
        #ifdef KINDLE_BUILD
        system("lipc-set-prop -s com.lab126.keyboard close com.github.monochromewhippoorwill.vndsk");
        #endif
        gtk_widget_show_all(soundConfigWindow);
        return;
    }
    gtk_widget_hide(numberEntryWindow);
    #ifdef KINDLE_BUILD
    system("lipc-set-prop -s com.lab126.keyboard close com.github.monochromewhippoorwill.vndsk");
    #endif
    configMusicVolume = strtol(gtk_entry_get_text(GTK_ENTRY(numberLabelEntry)), NULL, 10);
    char newVolumeLabel[20];
    snprintf(newVolumeLabel, sizeof(newVolumeLabel), "Music Volume: %d", configMusicVolume);
    gtk_button_set_label(GTK_BUTTON(musicVolumeConfigButton), newVolumeLabel);
    gtk_widget_show_all(soundConfigWindow);
    return;
}

void sfxVolumeButtonPressed(GtkWidget *button, gpointer data) {
    (void)button;
    (void)data;

    gtk_widget_hide(soundConfigWindow);
    char currentVolumeAmount[5];
    snprintf(currentVolumeAmount, sizeof(currentVolumeAmount), "%d", configSFXVolume);
    gtk_entry_set_text(GTK_ENTRY(numberLabelEntry), currentVolumeAmount);
    gtk_window_set_transient_for(GTK_WINDOW(numberEntryWindow), GTK_WINDOW(mainWindow));
    gtk_widget_show_all(numberEntryWindow);
    if (gtk_dialog_run(GTK_DIALOG(numberEntryWindow)) != -3) {
        gtk_widget_hide(numberEntryWindow);
        #ifdef KINDLE_BUILD
        system("lipc-set-prop -s com.lab126.keyboard close com.github.monochromewhippoorwill.vndsk");
        #endif
        gtk_widget_show_all(soundConfigWindow);
        return;
    }
    gtk_widget_hide(numberEntryWindow);
    #ifdef KINDLE_BUILD
    system("lipc-set-prop -s com.lab126.keyboard close com.github.monochromewhippoorwill.vndsk");
    #endif
    configSFXVolume = strtol(gtk_entry_get_text(GTK_ENTRY(numberLabelEntry)), NULL, 10);
    char newVolumeLabel[18];
    snprintf(newVolumeLabel, sizeof(newVolumeLabel), "SFX Volume: %d", configSFXVolume);
    gtk_button_set_label(GTK_BUTTON(sfxVolumeConfigButton), newVolumeLabel);
    gtk_widget_show_all(soundConfigWindow);
    return;
}

void saveLoadButtonPager(struct saveLoadButtons *buttonLabels) {
    g_signal_handlers_disconnect_matched(GTK_WIDGET(saveButton1), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(saveButtonPressed), NULL);
    g_signal_handlers_disconnect_matched(GTK_WIDGET(saveButton2), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(saveButtonPressed), NULL);
    g_signal_handlers_disconnect_matched(GTK_WIDGET(saveButton3), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(saveButtonPressed), NULL);
    g_signal_handlers_disconnect_matched(GTK_WIDGET(saveButton4), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(saveButtonPressed), NULL);
    g_signal_handlers_disconnect_matched(GTK_WIDGET(saveButton5), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(saveButtonPressed), NULL);
    g_signal_handlers_disconnect_matched(GTK_WIDGET(loadButton1), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(loadButtonPressed), NULL);
    g_signal_handlers_disconnect_matched(GTK_WIDGET(loadButton2), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(loadButtonPressed), NULL);
    g_signal_handlers_disconnect_matched(GTK_WIDGET(loadButton3), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(loadButtonPressed), NULL);
    g_signal_handlers_disconnect_matched(GTK_WIDGET(loadButton4), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(loadButtonPressed), NULL);
    g_signal_handlers_disconnect_matched(GTK_WIDGET(loadButton5), G_SIGNAL_MATCH_FUNC, 0, 0, NULL, G_CALLBACK(loadButtonPressed), NULL);

    gtk_widget_set_sensitive(GTK_WIDGET(loadButton1), FALSE);
    gtk_widget_set_sensitive(GTK_WIDGET(loadButton2), FALSE);
    gtk_widget_set_sensitive(GTK_WIDGET(loadButton3), FALSE);
    gtk_widget_set_sensitive(GTK_WIDGET(loadButton4), FALSE);
    gtk_widget_set_sensitive(GTK_WIDGET(loadButton5), FALSE);
    if (buttonLabels->labels[(buttonLabels->currentPage * 5)][0] != '\0') {
        gtk_widget_set_sensitive(GTK_WIDGET(loadButton1), TRUE);
    }
    if (buttonLabels->labels[(buttonLabels->currentPage * 5) + 1][0] != '\0') {
        gtk_widget_set_sensitive(GTK_WIDGET(loadButton2), TRUE);
    }
    if (buttonLabels->labels[(buttonLabels->currentPage * 5) + 2][0] != '\0') {
        gtk_widget_set_sensitive(GTK_WIDGET(loadButton3), TRUE);
    }
    if (buttonLabels->labels[(buttonLabels->currentPage * 5) + 3][0] != '\0') {
        gtk_widget_set_sensitive(GTK_WIDGET(loadButton4), TRUE);
    }
    if (buttonLabels->labels[(buttonLabels->currentPage * 5) + 4][0] != '\0') {
        gtk_widget_set_sensitive(GTK_WIDGET(loadButton5), TRUE);
    }

    char label1[106];
    char label2[106];
    char label3[106];
    char label4[106];
    char label5[106];
    snprintf(label1, sizeof(label1), "%d. %s", (buttonLabels->currentPage * 5) + 1, buttonLabels->labels[(buttonLabels->currentPage * 5)]);
    snprintf(label2, sizeof(label2), "%d. %s", (buttonLabels->currentPage * 5) + 2, buttonLabels->labels[(buttonLabels->currentPage * 5) + 1]);
    snprintf(label3, sizeof(label3), "%d. %s", (buttonLabels->currentPage * 5) + 3, buttonLabels->labels[(buttonLabels->currentPage * 5) + 2]);
    snprintf(label4, sizeof(label4), "%d. %s", (buttonLabels->currentPage * 5) + 4, buttonLabels->labels[(buttonLabels->currentPage * 5) + 3]);
    snprintf(label5, sizeof(label5), "%d. %s", (buttonLabels->currentPage * 5) + 5, buttonLabels->labels[(buttonLabels->currentPage * 5) + 4]);

    g_signal_connect(saveButton1, "activate", G_CALLBACK(saveButtonPressed), GINT_TO_POINTER((buttonLabels->currentPage * 5) + 1));
    g_signal_connect(loadButton1, "activate", G_CALLBACK(loadButtonPressed), GINT_TO_POINTER((buttonLabels->currentPage * 5) + 1));
    gtk_menu_item_set_label(GTK_MENU_ITEM(saveButton1), label1);
    gtk_menu_item_set_label(GTK_MENU_ITEM(loadButton1), label1);
    g_signal_connect(saveButton2, "activate", G_CALLBACK(saveButtonPressed), GINT_TO_POINTER((buttonLabels->currentPage * 5) + 2));
    g_signal_connect(loadButton2, "activate", G_CALLBACK(loadButtonPressed), GINT_TO_POINTER((buttonLabels->currentPage * 5) + 2));
    gtk_menu_item_set_label(GTK_MENU_ITEM(saveButton2), label2);
    gtk_menu_item_set_label(GTK_MENU_ITEM(loadButton2), label2);
    g_signal_connect(saveButton3, "activate", G_CALLBACK(saveButtonPressed), GINT_TO_POINTER((buttonLabels->currentPage * 5) + 3));
    g_signal_connect(loadButton3, "activate", G_CALLBACK(loadButtonPressed), GINT_TO_POINTER((buttonLabels->currentPage * 5) + 3));
    gtk_menu_item_set_label(GTK_MENU_ITEM(saveButton3), label3);
    gtk_menu_item_set_label(GTK_MENU_ITEM(loadButton3), label3);
    g_signal_connect(saveButton4, "activate", G_CALLBACK(saveButtonPressed), GINT_TO_POINTER((buttonLabels->currentPage * 5) + 4));
    g_signal_connect(loadButton4, "activate", G_CALLBACK(loadButtonPressed), GINT_TO_POINTER((buttonLabels->currentPage * 5) + 4));
    gtk_menu_item_set_label(GTK_MENU_ITEM(saveButton4), label4);
    gtk_menu_item_set_label(GTK_MENU_ITEM(loadButton4), label4);
    g_signal_connect(saveButton5, "activate", G_CALLBACK(saveButtonPressed), GINT_TO_POINTER((buttonLabels->currentPage * 5) + 5));
    g_signal_connect(loadButton5, "activate", G_CALLBACK(loadButtonPressed), GINT_TO_POINTER((buttonLabels->currentPage * 5) + 5));
    gtk_menu_item_set_label(GTK_MENU_ITEM(saveButton5), label5);
    gtk_menu_item_set_label(GTK_MENU_ITEM(loadButton5), label5);

    return;
}

gboolean nextSaveLoadPageReleased(GtkWidget *button, GdkEventButton *clickTypeStruct, gpointer buttonStruct) {
    (void)buttonStruct;
    if (clickTypeStruct->button == 1) {
        if (button == saveButtonNext || button == loadButtonNext) {
            if (saveLoadButtonLabels->currentPage == 19) {
                saveLoadButtonLabels->currentPage = 0;
            } else {
                saveLoadButtonLabels->currentPage++;
            }
        } else if (button == saveButtonPrevious || button == loadButtonPrevious) {
            if (saveLoadButtonLabels->currentPage == 0) {
                saveLoadButtonLabels->currentPage = 19;
            } else {
                saveLoadButtonLabels->currentPage--;
            }
        }
        saveLoadButtonPager(saveLoadButtonLabels);
        return TRUE;
    }
    return FALSE;
}

gboolean getKeyboard(GtkWidget *widget, GdkEventButton *button, gpointer data) {
    (void)data;
    (void)widget;
    (void)button;
    #ifdef KINDLE_BUILD
    system("lipc-set-prop -s com.lab126.keyboard open com.github.monochromewhippoorwill.vndsk:Abc:0");
    #endif
    return FALSE;
}

gboolean getNumpad(GtkWidget *widget, GdkEventButton *button, gpointer data) {
    (void)data;
    (void)widget;
    (void)button;
    #ifdef KINDLE_BUILD
    system("lipc-set-prop -s com.lab126.keyboard open com.github.monochromewhippoorwill.vndsk:123:0");
    #endif
    return FALSE;
}

gboolean closeKeyboard(GtkWidget *widget, GdkEventFocus *event, gpointer data) {
    (void)data;
    (void)widget;
    (void)event;
    #ifdef KINDLE_BUILD
    system("lipc-set-prop -s com.lab126.keyboard close com.github.monochromewhippoorwill.vndsk");
    #endif
    return FALSE;
}
