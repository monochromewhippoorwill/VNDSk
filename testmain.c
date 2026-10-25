
/*
 * testmain.c - a throwaway test driver for scrint.c
 *
 * Loads a .scr file using your scrint() function, prints every
 * instruction it produced, then frees everything.
 *
 * Build (from the folder containing scrint.c, scrinfo.h, and this file):
 *   gcc -Wall -Wextra -g -fsanitize=address,undefined scrint.c testmain.c -o scrtest
 *
 * Run:
 *   ./scrtest path/to/script.scr
 */

#include <stdio.h>
#include "scrinfo.h"

/* Same order as your enum, so names[cmd] gives a readable label. */
static const char *names[] = {
    "BG", "SI", "SO", "MU", "TE", "CH", "SV", "GV", "JP",
    "DL", "RD", "LB", "GT", "FCT", "CT", "IF", "FI"
};

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s file.scr\n", argv[0]);
        return 1;
    }

    int count;
    struct instructionsList *list = scrint(argv[1], &count);

    if (list == NULL) {
        fprintf(stderr, "scrint failed (see message above)\n");
        return 1;
    }

    for (int i = 0; i < count; i++) {
        printf("%4d  %-3s  match=%3d  arg='%s'\n",
               i, names[list[i].cmd], list[i].match, list[i].arg);
    }
    printf("\n%d instructions loaded\n", count);

    cleanInstructionsList(list, count);
    list = NULL;
    return 0;
}
