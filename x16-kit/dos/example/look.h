/* look.h — what both dos's host test (test/test_dos.c) and its X16
   example (example/look.c) do and print: the drive's status at the
   start, commands (MD, CD, a file erased, RD, a bad one, a missing
   folder), and listings of a folder test.sh fills (all, a pattern,
   folders only, a path), each sorted. Part of x16-kit (MIT licence; see
   ../README.md). */
#ifndef DOS_LOOK_H
#define DOS_LOOK_H

#include <stdio.h>
#include <string.h>

#include "dos.h"

static char names[24][17];
static uint8_t nn;

static int cmp(const void *a, const void *b) { return strcmp((const char *)a, (const char *)b); }

/* a listing, sorted, folders with a / */
static void list(const char *what, const char *path, const char *pattern, bool dirs_only)
{
    char name[17];
    bool d;
    nn = 0;
    if (!dos_dir_open(path, pattern, dirs_only)) {
        printf("%s: can't\n", what);
        return;
    }
    while (dos_dir_next(name, sizeof name, &d) && nn < 24) {
        strcpy(names[nn], name);
        if (d)
            strcat(names[nn], "/");
        nn++;
    }
    dos_dir_close();
    /* (insertion sort: qsort is big on the X16) */
    for (uint8_t i = 1; i < nn; i++)
        for (uint8_t j = i; j > 0 && cmp(names[j - 1], names[j]) > 0; j--) {
            char t[17];
            strcpy(t, names[j]);
            strcpy(names[j], names[j - 1]);
            strcpy(names[j - 1], t);
        }
    printf("%s:", what);
    for (uint8_t i = 0; i < nn; i++)
        printf(" %s", names[i]);
    printf("\n");
}

static void look(void)
{
    printf("start %u\n", dos_status(0, 0));
    printf("cd list %u\n", dos_command("CD:LIST"));
    list("all", "", "", false);
    list("fs", "", "*.FS", false);
    list("b?", "", "B?.TXT", false);
    list("dirs", "", "", true);
    printf("md new %u\n", dos_command("MD:NEW"));
    list("with new", "", "", true);
    printf("rd new %u\n", dos_command("RD:NEW"));
    printf("cd .. %u\n", dos_command("CD:.."));
    list("path", "LIST/SUB", "", false);
    list("after path", "", "LIST", false);
    printf("cd missing %u\n", dos_command("CD:NOSUCH"));
    printf("bad %u\n", dos_command("XYZZY"));
    printf("erase %u\n", dos_command("S:LIST/GONE.TXT"));
    list("erased", "LIST", "GONE*", false);
}

#endif
