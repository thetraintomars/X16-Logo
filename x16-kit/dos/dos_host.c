/* dos_host.c — the drive on a PC (dos.h): a folder (dos_host_root), its
   listing (with * and ? patterns, case ignored), and the commands CD,
   S, MD, RD; status 00 or 62 (no such file or folder), 31 for anything
   else. For a program's tests. Part of x16-kit (MIT licence; see
   README.md). */
#if !defined(__mos__)
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "dos.h"

const char *dos_host_root = ".";
static char cwd[512]; /* below the root: "" or "a/b" */
static uint8_t last; /* the status since last read (00 at the start, as the X16's) */

static void full(const char *name, char *out, size_t n)
{
    snprintf(out, n, "%s/%s%s%s", dos_host_root, cwd, *cwd ? "/" : "", name);
}

uint8_t dos_status(char *msg, uint8_t max)
{
    uint8_t s = last;
    last = 0;
    if (msg && max)
        snprintf(msg, max, "%02u,%s,00,00", s, s == 0 ? " OK" : s == 1 ? " FILES SCRATCHED" : s == 62 ? " FILE NOT FOUND" : " SYNTAX ERROR");
    return s;
}

static uint8_t command(const char *c)
{
    char p[1024];
    if (!strncmp(c, "CD:", 3)) {
        const char *a = c + 3;
        if (!strcmp(a, "..")) {
            char *slash = strrchr(cwd, '/');
            if (slash)
                *slash = 0;
            else if (*cwd)
                *cwd = 0;
            return 0;
        }
        if (!strcmp(a, "//") || !strcmp(a, "/")) {
            *cwd = 0;
            return 0;
        }
        full(a, p, sizeof p);
        struct stat st;
        if (stat(p, &st) || !S_ISDIR(st.st_mode))
            return 62;
        size_t n = strlen(cwd);
        snprintf(cwd + n, sizeof cwd - n, "%s%s", n ? "/" : "", a);
        return 0;
    }
    if (!strncmp(c, "S:", 2)) {
        full(c + 2, p, sizeof p);
        return unlink(p) ? 1 : 1; /* "files scratched", a count either way */
    }
    if (!strncmp(c, "MD:", 3)) {
        full(c + 3, p, sizeof p);
        return mkdir(p, 0755) ? 62 : 0;
    }
    if (!strncmp(c, "RD:", 3)) {
        full(c + 3, p, sizeof p);
        return rmdir(p) ? 62 : 0;
    }
    return 30; /* (CMDR-DOS: a command it doesn't know) */
}

uint8_t dos_command_msg(const char *cmd, char *msg, uint8_t max)
{
    last = command(cmd);
    return dos_status(msg, max);
}

uint8_t dos_command(const char *cmd) { return dos_command_msg(cmd, 0, 0); }

static DIR *dir;
static uint8_t depth;
static bool only_dirs;
static char pat[64];
static char here[1024];

static bool match(const char *p, const char *s)
{
    for (; *p; ++p, ++s) {
        if (*p == '*')
            return true; /* (CMDR-DOS: a * ends the pattern) */
        if (!*s || (*p != '?' && toupper((unsigned char)*p) != toupper((unsigned char)*s)))
            return false;
    }
    return !*s;
}

bool dos_dir_open(const char *path, const char *pattern, bool dirs_only)
{
    depth = 0;
    if (*path) {
        char c[256];
        snprintf(c, sizeof c, "CD:%s", path);
        if (dos_command(c) >= 20)
            return false;
        depth = 1;
        for (const char *q = path; *q; ++q)
            depth += *q == '/';
    }
    snprintf(pat, sizeof pat, "%s", *pattern ? pattern : "*");
    only_dirs = dirs_only;
    full("", here, sizeof here);
    dir = opendir(here);
    return dir != 0;
}

bool dos_dir_next(char *name, uint8_t max, bool *is_dir)
{
    struct dirent *e;
    while (dir && (e = readdir(dir)) != 0) {
        if (e->d_name[0] == '.')
            continue;
        char p[1100];
        snprintf(p, sizeof p, "%s%s", here, e->d_name);
        struct stat st;
        if (stat(p, &st))
            continue;
        bool d = S_ISDIR(st.st_mode);
        if ((only_dirs && !d) || !match(pat, e->d_name))
            continue;
        snprintf(name, max, "%s", e->d_name);
        *is_dir = d;
        return true;
    }
    return false;
}

void dos_dir_close(void)
{
    if (dir)
        closedir(dir);
    dir = 0;
    for (; depth > 0; --depth)
        dos_command("CD:..");
}
#endif
