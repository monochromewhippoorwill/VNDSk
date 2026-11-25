#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vndskinfo.h"
#include "gtkfuncs.h"
#include "var.h"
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

static struct typing typingCurrent;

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

    struct fullHistory *historyTestText = makeHistory(history);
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
    typingCurrent.id = g_timeout_add(30, typingTick, &typingCurrent);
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
    printf("picked %d\n", number);
    runScript(FALSE);
}

void showChoices(struct vnHistory *choices) {
    gtk_container_foreach(GTK_CONTAINER(choiceBox), destroyChoice, NULL);

    if (!choices->lines) {
        fprintf(stderr, "No choices in Choice line\n");
        return;
    }
    int i = 0;
    while (i < choices->count) {
        GtkWidget *buttonChoice = gtk_button_new_with_label(choices->lines[i]);
        GtkWidget *buttonLabel = gtk_bin_get_child(GTK_BIN(buttonChoice));
        gtk_label_set_line_wrap(GTK_LABEL(label), TRUE);
        gtk_box_pack_start(GTK_BOX(choiceBox), buttonChoice, FALSE, FALSE, 3);
        g_signal_connect(buttonChoice, "clicked", G_CALLBACK(choiceSelector), GINT_TO_POINTER(i + 1));
        i++;
    }
    gtk_widget_hide(textBox);
    gtk_widget_show_all(choiceWindow);
}

gboolean textAreaPressed(GtkWidget *fizz, GdkEventButton *buzz, gpointer fizzbuzz) {
    (void)fizz;
    (void)buzz;
    (void)fizzbuzz;
    if (!novelState || !novelState->script) {
        fprintf(stderr, "fizzbuzz\n");
        return FALSE;
    }
    runScript(TRUE);
    return TRUE;
}
