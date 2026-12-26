/* hal_host.c — native build of the HAL for fast testing on macOS/Linux.
 *
 * Console  -> stdin/stdout
 * Graphics -> in-memory 320x240 framebuffer, written as a PPM image on
 *             shutdown if the LOGO_SCREEN environment variable names a file
 * Sound    -> logged to stdout as "[snd ...]" lines when LOGO_TRACE_SND is set
 * Banks    -> simulated; LOGO_BANKS sets the count (default 256 = 2 MB)
 */
#include <signal.h>
#include <dirent.h>
#include <fnmatch.h>
#include <stdio.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "hal/hal.h"
#include "prims/song.h"
#include "hal/hires.h"
#include "core/bank.h"
#include "core/module.h"
#include "services/motion.h"

static uint8_t *banks;
static uint16_t bank_count = 256;
static uint8_t cur_bank;
uint8_t *hal_host_window;

/* stand-ins for VERA's VRAM bitmap and palette (hal/hires_io.h): the
   bitmap is GFX_BYTES in either mode, laid out as on the X16, so the
   screen checksums are the X16's */
uint8_t hal_host_vram[GFX_BYTES];
uint32_t hal_host_vr;
int8_t hal_host_vr_step;
#define fb(x, y) hal_host_vram[(uint32_t)(y) * GFX_WIDTH + (uint32_t)(x)]   /* lo-res */
/* VERA's default palette, 12-bit 0xRGB (from the x16-emulator's
   src/video.c, 2-clause BSD: docs/THIRD_PARTY.md); dithering in
   GFX_HIRES and the LOGO_SCREEN picture use it */
uint16_t hal_host_pal[256] = {
    0x000, 0xFFF, 0x800, 0xAFE, 0xC4C, 0x0C5, 0x00A, 0xEE7,
    0xD85, 0x640, 0xF77, 0x333, 0x777, 0xAF6, 0x08F, 0xBBB,
    0x000, 0x111, 0x222, 0x333, 0x444, 0x555, 0x666, 0x777,
    0x888, 0x999, 0xAAA, 0xBBB, 0xCCC, 0xDDD, 0xEEE, 0xFFF,
    0x211, 0x433, 0x644, 0x866, 0xA88, 0xC99, 0xFBB, 0x211,
    0x422, 0x633, 0x844, 0xA55, 0xC66, 0xF77, 0x200, 0x411,
    0x611, 0x822, 0xA22, 0xC33, 0xF33, 0x200, 0x400, 0x600,
    0x800, 0xA00, 0xC00, 0xF00, 0x221, 0x443, 0x664, 0x886,
    0xAA8, 0xCC9, 0xFEB, 0x211, 0x432, 0x653, 0x874, 0xA95,
    0xCB6, 0xFD7, 0x210, 0x431, 0x651, 0x862, 0xA82, 0xCA3,
    0xFC3, 0x210, 0x430, 0x640, 0x860, 0xA80, 0xC90, 0xFB0,
    0x121, 0x343, 0x564, 0x786, 0x9A8, 0xBC9, 0xDFB, 0x121,
    0x342, 0x463, 0x684, 0x8A5, 0x9C6, 0xBF7, 0x120, 0x241,
    0x461, 0x582, 0x6A2, 0x8C3, 0x9F3, 0x120, 0x240, 0x360,
    0x480, 0x5A0, 0x6C0, 0x7F0, 0x121, 0x343, 0x465, 0x686,
    0x8A8, 0x9CA, 0xBFC, 0x121, 0x242, 0x364, 0x485, 0x5A6,
    0x6C8, 0x7F9, 0x020, 0x141, 0x162, 0x283, 0x2A4, 0x3C5,
    0x3F6, 0x020, 0x041, 0x061, 0x082, 0x0A2, 0x0C3, 0x0F3,
    0x122, 0x344, 0x466, 0x688, 0x8AA, 0x9CC, 0xBFF, 0x122,
    0x244, 0x366, 0x488, 0x5AA, 0x6CC, 0x7FF, 0x022, 0x144,
    0x166, 0x288, 0x2AA, 0x3CC, 0x3FF, 0x022, 0x044, 0x066,
    0x088, 0x0AA, 0x0CC, 0x0FF, 0x112, 0x334, 0x456, 0x668,
    0x88A, 0x9AC, 0xBCF, 0x112, 0x224, 0x346, 0x458, 0x56A,
    0x68C, 0x79F, 0x002, 0x114, 0x126, 0x238, 0x24A, 0x35C,
    0x36F, 0x002, 0x014, 0x016, 0x028, 0x02A, 0x03C, 0x03F,
    0x112, 0x334, 0x546, 0x768, 0x98A, 0xB9C, 0xDBF, 0x112,
    0x324, 0x436, 0x648, 0x85A, 0x96C, 0xB7F, 0x102, 0x214,
    0x416, 0x528, 0x62A, 0x83C, 0x93F, 0x102, 0x204, 0x306,
    0x408, 0x50A, 0x60C, 0x70F, 0x212, 0x434, 0x646, 0x868,
    0xA8A, 0xC9C, 0xFBE, 0x211, 0x423, 0x635, 0x847, 0xA59,
    0xC6B, 0xF7D, 0x201, 0x413, 0x615, 0x826, 0xA28, 0xC3A,
    0xF3C, 0x201, 0x403, 0x604, 0x806, 0xA08, 0xC09, 0xF0B,
};
/* turtle sprites 1..SPR_TURTLES, for the PPM's markers */
static struct { bool visible; int16_t x, y; uint8_t k; } spr[SPR_TURTLES + 1];
static bool trace_snd;

/* Ctrl+C (SIGINT) asks the running program to stop, as the STOP key
   does on the X16 (hal_stop_key) */
static volatile sig_atomic_t stop_requested;
static void on_sigint(int sig)
{
    (void)sig;
    stop_requested = 1;
}

bool hal_stop_key(void)
{
    if (con_more_stopped())   /* STOP at MORE's pause */
        return true;
    if (!stop_requested)
        return false;
    stop_requested = 0;
    return true;
}

void hal_init(void)
{
    signal(SIGINT, on_sigint);
    const char *nb = getenv("LOGO_BANKS");
    if (nb) {
        long n = strtol(nb, NULL, 10);
        if (n >= 2 && n <= 256)
            bank_count = (uint16_t)n;
    }
    banks = calloc(bank_count, BANK_SIZE);
    if (!banks) {
        fprintf(stderr, "out of memory\n");
        exit(2);
    }
    mem_bank_set(0);
    trace_snd = getenv("LOGO_TRACE_SND") != NULL;
    gfx_clear(0);
}


/* sprite image k's pixel (sx, sy): its colour, 0 transparent, or -1
   with no images (a crude green cross instead). Turtle and triangle
   images come from assets/sprites/TURTLES.BIN (tools/make_sprites.py;
   LOGO_SPRITES names another), as the X16 loads them; shapes from PUTSH. */
static uint8_t shapes[SPR_SHAPES][16][16];
static int spr_pixel(uint8_t k, int sx, int sy)
{
    static uint8_t img[54 * 128];
    static int loaded;   /* 0 not tried, 1 loaded, -1 missing */
    if (k >= SPR_IMG_SHAPE)
        return shapes[k - SPR_IMG_SHAPE][sy][sx];
    if (!loaded) {
        const char *p = getenv("LOGO_SPRITES");
        FILE *f = fopen(p ? p : "assets/sprites/TURTLES.BIN", "rb");
        loaded = f && fread(img, 1, sizeof img, f) == sizeof img ? 1 : -1;
        if (f)
            fclose(f);
    }
    if (loaded < 0)
        return sx == 8 || sy == 8 ? 5 : 0;
    uint8_t b = img[k * 128 + sy * 8 + sx / 2];
    return sx & 1 ? b & 15 : b >> 4;
}

static uint8_t tile_pixel(int x, int y);   /* the text layer (below) */

static void write_ppm(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) {
        perror(path);
        return;
    }
    int w = gfx_width(), h = gfx_height();
    bool hires = gfx_mode_get() == GFX_HIRES;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            uint8_t c = hires ? (uint8_t)(240 + ((hal_host_vram[y * 160 + x / 4] >> (2 * (3 - (x & 3)))) & 3))
                              : fb(x, y);
            if (!hires)   /* the X16 shows sprites only in 320x240 */
                for (int n = SPR_TURTLES; n >= 1; --n) {   /* 1 on top, as VERA */
                    int sx = x - (spr[n].x - 8), sy = y - (spr[n].y - 8);
                    if (spr[n].visible && sx >= 0 && sx < 16 && sy >= 0 && sy < 16) {
                        int v = spr_pixel(spr[n].k, sx, sy);
                        if (v > 0)
                            c = (uint8_t)v;
                    }
                }
            if (!hires) {   /* the text layer, over the sprites */
                uint8_t t = tile_pixel(x, y);
                if (t)
                    c = t;
            }
            uint16_t v = hal_host_pal[c];   /* 4 bits each: 0xF -> 0xFF */
            uint8_t rgb[3] = {(uint8_t)((v >> 8 & 15) * 17), (uint8_t)((v >> 4 & 15) * 17),
                              (uint8_t)((v & 15) * 17)};
            fwrite(rgb, 1, 3, f);
        }
    fclose(f);
}

void hal_shutdown(void)
{
    const char *path = getenv("LOGO_SCREEN");
    if (path)
        write_ppm(path);
    free(banks);
    banks = NULL;
    fflush(stdout);
}

/* ---- console --------------------------------------------------------- */
static void cursor_step(char c);   /* the text window, below */
static void text_resize(void);
void con_putc(char c)
{
    if (!con_redirected(c) && con_more_pass(c)) {   /* not a file; MORE */
        putchar(c);
        cursor_step(c);
    }
}

int con_getc(void)
{
    fflush(stdout);
    int c = getchar();
    return c == EOF ? -1 : c;
}

int con_poll(void) { return -1; }   /* no async keyboard on host */

/* standard input is a file or a pipe: its next character, no waiting */
int con_getc_wait(uint16_t ticks)
{
    (void)ticks;
    return con_getc();
}

/* standard input is a file or a pipe: a character is "waiting" unless
   it has ended (UCBLogo's KEYP reading a file) */
bool con_keyp(void)
{
    int c = getchar();
    if (c == EOF)
        return false;
    ungetc(c, stdin);
    return true;
}

/* the text layer's cells and glyphs that tiles set (services/tiles.c),
   kept only so the LOGO_SCREEN picture shows tiles as the X16 would:
   the host's text goes to stdout, so a cell counts only while its
   character has a glyph from con_glyph */
static uint8_t cell_ch[30][40], cell_attr[30][40];
static uint8_t glyph[256][8];
static bool glyph_set[256];

void con_cell(uint8_t x, uint8_t y, uint8_t ch, uint8_t attr)
{
    if (x < 40 && y < 30) {
        cell_ch[y][x] = ch;
        cell_attr[y][x] = attr;
    }
}
void con_glyph(uint8_t c, const uint8_t rows[8])
{
    memcpy(glyph[c], rows, 8);
    glyph_set[c] = true;
}

/* screen pixel (x, y)'s tile colour: 0 transparent (320x240 only) */
static uint8_t tile_pixel(int x, int y)
{
    uint8_t ch = cell_ch[y / 8][x / 8], attr = cell_attr[y / 8][x / 8];
    if (!glyph_set[ch])
        return 0;
    return glyph[ch][y % 8] & (0x80 >> (x % 8)) ? attr & 15 : attr >> 4;
}

uint16_t con_resume;   /* (the host's prompt never returns CON_EVENT) */
bool con_event_quiet(void) { return false; }
uint8_t con_wake;

int con_readline(char *buf, uint16_t max)
{
    fflush(stdout);
    uint16_t n = 0;
    int c;
    int8_t back = -1;   /* Up/Down in the input: history (con_recall) */
    bool cut = false;   /* a longer line: said, not run cut short */
    while ((c = getchar()) != EOF && c != '\n')
        if (c == 0x03)   /* the STOP key as a byte in the input (tests) */
            return CON_STOP;
        else if (c == CON_KEY_UP || c == CON_KEY_DOWN)
            n = con_recall(&back, (uint8_t)c, buf, max, n);
        else if (c != '\r' && n + 1 < max)
            buf[n++] = (char)c;
        else if (c != '\r')
            cut = true;
    buf[n] = 0;
    if (c == EOF && n == 0)
        return -1;
    return cut ? n | HAL_LONG : n;
}

bool con_interactive(void) { return isatty(0); }

/* ---- files ----------------------------------------------------------- */

static FILE *files[HAL_FILES];
/* C needs an fseek between reading and writing the same file (update
   mode): the last thing done to each, 'r' or 'w' */
static char last_op[HAL_FILES];

static void switch_to(int8_t h, char op)
{
    if (last_op[h] && last_op[h] != op)
        fseek(files[h], 0, SEEK_CUR);
    last_op[h] = op;
}

/* name's path under $LOGO_FSROOT (lib by default), case ignored as FAT
   and CMDR-DOS ignore it: each part that isn't there as given takes the
   spelling of the one in its folder that matches, so "logolib/pon.lg
   finds LOGOLIB/PON.LG on a case-sensitive disk (Linux). A part with no
   match is kept as given, for a file being made. */
static void fs_path(const char *name, char *path, size_t size)
{
    const char *root = getenv("LOGO_FSROOT");
    size_t n = (size_t)snprintf(path, size, "%s", root ? root : "lib");
    while (*name && n + 1 < size) {
        while (*name == '/')
            ++name;
        size_t len = strcspn(name, "/");
        if (len == 0)
            break;
        size_t base = n;
        n += (size_t)snprintf(path + n, size - n, "/%.*s", (int)len, name);
        if (n >= size) {
            n = size - 1;
            break;
        }
        struct stat st;
        if (stat(path, &st) != 0) {   /* not there as given: look for it */
            path[base] = 0;
            DIR *d = opendir(path);
            path[base] = '/';
            struct dirent *e;
            while (d && (e = readdir(d)) != NULL)
                if (strlen(e->d_name) == len && strncasecmp(e->d_name, name, len) == 0) {
                    memcpy(path + base + 1, e->d_name, len);
                    break;
                }
            if (d)
                closedir(d);
        }
        name += len;
    }
    if (*name == '/' && n + 1 < size) {   /* a folder's name ends in / */
        path[n++] = '/';
        path[n] = 0;
    }
}

/* the room on the card (hal.h), simulated: LOGO_FREE_KB is the free
   space when Logo starts, and every byte written uses it up (no limit
   without it); wrote[] as on the X16 */
uint16_t hal_room = HAL_ROOM_ANY;
uint32_t hal_room_kb = HAL_ROOM_ANY_KB;
bool hal_full;
static uint64_t host_written;
static uint8_t wrote[HAL_FILES], room_tick;

/* as x16/room.c, from LOGO_FREE_KB less what has been written */
bool hal_room_for(uint32_t n)
{
    const char *e = getenv("LOGO_FREE_KB");
    hal_room = HAL_ROOM_ANY;
    hal_room_kb = HAL_ROOM_ANY_KB;
    if (!e)
        return true;
    uint64_t kb = strtoul(e, NULL, 10);
    kb = kb > host_written / 1024 ? kb - host_written / 1024 : 0;
    kb = kb > HAL_MARGIN_KB ? kb - HAL_MARGIN_KB : 0;
    hal_room_kb = (uint32_t)kb;
    hal_room = kb >= HAL_ROOM_MAX / 4 ? HAL_ROOM_MAX : (uint16_t)(kb * 4);
    return (n + 255) >> 8 <= hal_room;
}

int8_t hal_fopen(const char *name, char mode)
{
    hal_full = mode != 'r' && !hal_room_for(1);
    if (hal_full)
        return -1;
    int8_t h = 0;
    while (h < HAL_FILES && files[h])
        ++h;
    if (h == HAL_FILES)
        return -1;
    char path[512];
    fs_path(name, path, sizeof path);
    if (mode == 'u') {   /* read and write; made if missing; at its end */
        files[h] = fopen(path, "r+b");
        if (!files[h])
            files[h] = fopen(path, "w+b");
        if (files[h])
            fseek(files[h], 0, SEEK_END);
    } else
        files[h] = fopen(path, mode == 'w' ? "wb" : mode == 'a' ? "ab" : "rb");
    last_op[h] = 0;
    return files[h] ? h : -1;
}

bool hal_fdelete(const char *name)
{
    char path[512];
    fs_path(name, path, sizeof path);
    struct stat st;   /* a file, not a folder (as the X16's open to read) */
    if (stat(path, &st) != 0 || S_ISDIR(st.st_mode))
        return false;
    return remove(path) == 0;
}

int hal_freadline(int8_t h, char *buf, uint16_t max)
{
    uint16_t n = 0, cut = 0;
    int c;
    switch_to(h, 'r');
    while ((c = fgetc(files[h])) != EOF && c != '\n') {
        if (c == '\r') {   /* \r, \r\n or \n ends a line, as on the X16 */
            int d = fgetc(files[h]);
            if (d != '\n' && d != EOF)
                ungetc(d, files[h]);
            break;
        }
        if (n + 1 < max)
            buf[n++] = (char)c;
        else
            cut = HAL_LONG;
    }
    buf[n] = 0;
    if (c == EOF && n == 0)
        return -1;
    return (int)(n | cut);
}

int hal_fgetc(int8_t h)
{
    switch_to(h, 'r');
    int c = fgetc(files[h]);
    return c == EOF ? -1 : c;
}

bool hal_feof(int8_t h)
{
    switch_to(h, 'r');
    int c = fgetc(files[h]);
    if (c == EOF)
        return true;
    ungetc(c, files[h]);
    return false;
}

/* directory listings: opendir under $LOGO_FSROOT, names matched with
   fnmatch, case ignored (FAT and CMDR-DOS ignore case); dot files left
   out */
static DIR *dir;
static char dir_path[512], dir_pattern[64];
static bool dir_only;

bool hal_dir_open(const char *path, const char *pattern, bool dirs_only)
{
    fs_path(path, dir_path, sizeof dir_path);
    snprintf(dir_pattern, sizeof dir_pattern, "%s", *pattern ? pattern : "*");
    dir_only = dirs_only;
    dir = opendir(dir_path);
    return dir != NULL;
}

bool hal_dir_next(char *name, uint8_t max, bool *is_dir)
{
    struct dirent *e;
    while (dir && (e = readdir(dir)) != NULL) {
        if (e->d_name[0] == '.' || fnmatch(dir_pattern, e->d_name, FNM_CASEFOLD) != 0)
            continue;
        char full[1024];
        struct stat st;
        snprintf(full, sizeof full, "%s/%s", dir_path, e->d_name);
        bool d = stat(full, &st) == 0 && S_ISDIR(st.st_mode);
        if (dir_only && !d)
            continue;
        snprintf(name, max, "%s", e->d_name);
        *is_dir = d;
        return true;
    }
    return false;
}

void hal_dir_close(void)
{
    if (dir)
        closedir(dir);
    dir = NULL;
}

bool hal_fputc(int8_t h, char c)
{
    if (hal_room != HAL_ROOM_ANY && !++room_tick) {   /* as on the X16 */
        if (!hal_room && !hal_room_for(256)) {
            wrote[h] |= HAL_CUT;
            --room_tick;
            return false;
        }
        --hal_room;
    }
    switch_to(h, 'w');
    ++host_written;
    bool ok = fputc(c, files[h]) != EOF;
    if (!ok)
        wrote[h] |= HAL_WERR;
    return ok;
}

bool hal_ftell(int8_t h, uint32_t *pos)
{
    long p = ftell(files[h]);
    if (p < 0)
        return false;
    *pos = (uint32_t)p;
    return true;
}

bool hal_fseek(int8_t h, uint32_t pos)
{
    last_op[h] = 0;   /* a seek also allows the switch */
    return fseek(files[h], (long)pos, SEEK_SET) == 0;
}

uint8_t hal_fclose(int8_t h)
{
    if (h < 0 || h >= HAL_FILES || !files[h])
        return 0;
    uint8_t r = wrote[h];
    wrote[h] = 0;
    if (fclose(files[h]) != 0)
        r |= HAL_WERR;
    files[h] = NULL;
    return r;
}

/* ---- timing ---------------------------------------------------------- */
/* tests run at full speed: no real waiting, but the background sound
   queue advances by the ticks waited (snd_bg_tick) */
static char fm_buf[FM_TEXT_MAX + 256];
char *fm_text(void) { return fm_buf; }

void fm_play(uint8_t len)
{
    if (trace_snd)
        printf("[fm play \"%.*s\"]\n", len, fm_buf);
}

void fm_patch_load(uint8_t patch)
{
    if (trace_snd)
        printf("[fm patch %u]\n", patch);
}

void fm_stop(void)
{
    if (trace_snd)
        printf("[fm release]\n");
}

static void snd_bg_tick(void);
static uint32_t host_ticks;   /* the ticks WAIT has waited */
uint32_t hal_ticks(void) { return host_ticks; }

void hal_wait_ticks(uint16_t ticks)
{
    while (ticks--) {
        ++host_ticks;
        snd_bg_tick();
        motion_tick();   /* the X16's interrupt moves turtles each frame */
        if (mt_any)
            motion_drain();
    }
}

void motion_irq_start(void) {}   /* the host moves turtles in WAIT */

/* ---- banked RAM ------------------------------------------------------ */
uint16_t mem_bank_count(void) { return bank_count; }

bool hal_load_code(uint8_t first, uint8_t n)
{
    (void)first;
    (void)n;
    return true;   /* host code is not banked */
}

void mem_bank_set(uint8_t bank)
{
    cur_bank = bank < bank_count ? bank : (uint8_t)(bank % bank_count); /* wraps like HW */
    hal_host_window = banks + (size_t)cur_bank * BANK_SIZE;
}

uint8_t mem_bank_get(void) { return cur_bank; }

/* ---- graphics -------------------------------------------------------- */
/* Each routine looks at the mode (hal.h); hi-res is hal/hires.c. */
uint8_t gfx_m;
uint8_t gfx_xor;

void gfx_clear(uint8_t color)
{
    if (gfx_m)
        hires_clear(color);
    else
        memset(hal_host_vram, color, GFX_BYTES);
}

static void lo_plot(int16_t x, int16_t y, uint8_t color)
{
    if ((uint16_t)x < GFX_WIDTH && (uint16_t)y < GFX_HEIGHT)
        fb(x, y) = gfx_xor ? fb(x, y) ^ color : color;
}

void gfx_plot(int16_t x, int16_t y, uint8_t color)
{
    if (gfx_m)
        hires_plot(x, y, color);
    else
        lo_plot(x, y, color);
}

void gfx_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color)
{
    if (gfx_m) {
        hires_line(x0, y0, x1, y1, color);
        return;
    }
    int dx = abs(x1 - x0), dy = -abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    bool skip = gfx_xor == GFX_XOR_TAIL && (x0 != x1 || y0 != y1);
    for (;;) {
        if (!skip)
            lo_plot(x0, y0, color);
        skip = false;
        if (x0 == x1 && y0 == y1)
            break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

uint8_t gfx_read(int16_t x, int16_t y)
{
    if (gfx_m)
        return hires_read(x, y);
    return (uint16_t)x < GFX_WIDTH && (uint16_t)y < GFX_HEIGHT ? fb(x, y) : 0;
}

void gfx_span(int16_t x0, int16_t x1, int16_t y, uint8_t color)
{
    if (gfx_m) {
        hires_span(x0, x1, y, color);
        return;
    }
    if (y < 0 || y >= GFX_HEIGHT)
        return;
    for (int16_t x = x0 < 0 ? 0 : x0; x <= x1 && x < GFX_WIDTH; ++x)
        fb(x, y) = color;
}

uint16_t gfx_scan(int16_t x, int16_t end, int16_t y, uint8_t color, bool want)
{
    if (gfx_m)
        return hires_scan(x, end, y, color, want);
    int16_t step = end >= x ? 1 : -1;
    uint16_t n = 0;
    for (;; x += step) {
        if ((fb(x, y) == color) == want)
            return n;
        ++n;
        if (x == end)
            return n;
    }
}

bool gfx_leaves(uint8_t color, uint8_t old) { return gfx_m ? hires_leaves(color, old) : color == old; }
bool gfx_solid(uint8_t color) { return gfx_m ? hires_solid(color) : true; }

void gfx_set_mode(uint8_t m)
{
    if (mod_out & MOD_HIRES) {   /* as x16/gfx.c: always 320x240 */
        if (m == GFX_HIRES)
            module_missing(MOD_HIRES);
        gfx_clear(0);
        return;
    }
    hires_begin(m == GFX_HIRES);
    gfx_m = m;
    gfx_clear(0);
    con_more_cols = m == GFX_HIRES ? 80 : 40;   /* as the X16's text screen */
    con_more_rows = m == GFX_HIRES ? 59 : 29;
    text_resize();
}

void gfx_hires_colors(const uint8_t c[4]) { hires_colors(c); }
void gfx_dither(bool on) { hires_dither(on); }

void mouse_get(struct hal_mouse *m, bool take_click)
{
    static bool started;
    static struct hal_mouse ms = {GFX_WIDTH / 2 - 1, GFX_HEIGHT / 2 - 1, 0, 0, 0, 0};
    if (!started) {   /* where the X16's pointer starts, unless LOGO_MOUSE */
        started = true;
        const char *e = getenv("LOGO_MOUSE");
        int x, y, b = 0;
        if (e && sscanf(e, "%d %d %d", &x, &y, &b) >= 2) {
            ms.x = (int16_t)x;
            ms.y = (int16_t)y;
            ms.buttons = (uint8_t)(b & 7);
        }
        ms.cx = ms.x;
        ms.cy = ms.y;
        ms.click = ms.buttons & 1 ? 1 : ms.buttons & 2 ? 2 : ms.buttons & 4 ? 3 : 0;
    }
    *m = ms;
    if (take_click)
        ms.click = 0;
}

bool joy_get(uint8_t n, uint16_t *held)
{
    const char *e = getenv("LOGO_JOY");   /* "n held": one joystick */
    int jn, h;
    if (!e || sscanf(e, "%d %d", &jn, &h) != 2 || jn != n)
        return false;
    *held = (uint16_t)(h & 0xFFF);
    return true;
}

/* the same sum as the X16's, over the same bytes */
uint32_t gfx_checksum(void)
{
    uint16_t s1 = 0, s2 = 0;
    for (uint32_t i = 0; i < GFX_BYTES; ++i) {
        s1 = (uint16_t)(s1 + hal_host_vram[i]);
        s2 = (uint16_t)(s2 + s1);
    }
    return ((uint32_t)s2 << 16) | s1;
}

/* ---- screen layout and the text window ------------------------------
   Nothing is shown, but the cursor is kept as the X16's console keeps
   it (x16/console.c), so CURSOR gives the same answers: the text
   screen is 40x30 (80x60 in GFX_HIRES), the window its rows top..rows-1,
   and SPLITSCREEN moves the cursor to the bottom row. */
static uint8_t screen_mode = SCREEN_TEXT;
static uint8_t win_top, cur_x, cur_y;   /* cur_y counts from the screen's top */
static uint8_t text_cols(void) { return gfx_m ? 80 : 40; }
static uint8_t text_rows(void) { return gfx_m ? 60 : 30; }
static uint8_t split_n = 5;   /* SETSPLIT's rows, for 320x240 */
static uint8_t split_rows(void) { return gfx_m ? (uint8_t)(split_n * 2) : split_n; }

void screen_set(uint8_t mode)
{
    if (mode == SCREEN_TEXT)
        win_top = 0;
    else if (mode == SCREEN_SPLIT) {
        win_top = (uint8_t)(text_rows() - split_rows());
        cur_y = (uint8_t)(text_rows() - 1);
    }
    screen_mode = mode;
}
uint8_t screen_get(void) { return screen_mode; }

void screen_split_rows(uint8_t n)
{
    split_n = n;
    if (screen_mode != SCREEN_TEXT)
        screen_set(SCREEN_SPLIT);
}

/* a character printed on the screen: move the cursor as the X16 does */
static void cursor_step(char c)
{
    if (c == '\r')
        return;
    if (c != '\n' && ++cur_x < text_cols())
        return;
    cur_x = 0;
    if (cur_y + 1 < text_rows())
        ++cur_y;   /* else the window scrolls */
}

/* the 640x480 mode starts or ends: as x16/console.c con_resize */
static void text_resize(void)
{
    cur_x = cur_y = 0;
    if (screen_mode != SCREEN_TEXT)
        win_top = (uint8_t)(text_rows() - split_rows());
    if (screen_mode == SCREEN_SPLIT)
        screen_set(SCREEN_SPLIT);
}

void con_clear_text(void)
{
    cur_x = 0;
    cur_y = win_top;
}

void con_cursor(uint8_t *x, uint8_t *y)
{
    *x = cur_x;
    *y = (uint8_t)(cur_y - win_top);
}

bool con_set_cursor(uint16_t x, uint16_t y)
{
    if (x >= text_cols() || y >= (uint16_t)(text_rows() - win_top))
        return false;
    cur_x = (uint8_t)x;
    cur_y = (uint8_t)(win_top + y);
    return true;
}

/* ---- sprite ---------------------------------------------------------- */
/* shapes (above, by spr_pixel), so GETSH reads back what PUTSH wrote */
void spr_load_images(uint8_t bank) { (void)bank; }
void spr_shape_put_row(uint8_t s, uint8_t r, const uint8_t *px) { memcpy(shapes[s - 1][r], px, 16); }
void spr_shape_get_row(uint8_t s, uint8_t r, uint8_t *px) { memcpy(px, shapes[s - 1][r], 16); }
void spr_move(uint8_t n, int16_t x, int16_t y)
{
    if (n >= 1 && n <= SPR_TURTLES) {
        spr[n].x = x;
        spr[n].y = y;
    }
}

void spr_set(uint8_t n, int16_t x, int16_t y, uint8_t k, bool visible)
{
    if (n >= 1 && n <= SPR_TURTLES) {
        spr[n].visible = visible;
        spr[n].k = k;
        spr[n].x = x;
        spr[n].y = y;
    }
    spr_note(n, x, y, visible);   /* for WHEN [touching ...] */
}

/* ---- sound ----------------------------------------------------------- */
/* the same sum as the X16 test build, over the bytes the X16 writes to
   the PSG registers (src/hal/x16/sound.c) */
static uint16_t snd_sum1, snd_sum2;
static void snd_sum(uint8_t b)
{
    snd_sum1 = (uint16_t)(snd_sum1 + b);
    snd_sum2 = (uint16_t)(snd_sum2 + snd_sum1);
}

void snd_tone(uint8_t voice, uint16_t hz, uint8_t volume)
{
    if (voice >= SND_VOICES)
        return;
    if (trace_snd)
        printf("[snd voice=%u hz=%u vol=%u]\n", voice, hz, volume);
    uint16_t fw = SND_FREQ_WORD(hz);
    snd_sum(voice);
    snd_sum((uint8_t)fw);
    snd_sum((uint8_t)(fw >> 8));
    snd_sum((uint8_t)(0xC0 | (volume & 0x3F)));   /* both speakers */
    snd_sum(0x3F);                                /* square, 50% */
}

void snd_off(uint8_t voice)
{
    if (voice >= SND_VOICES)
        return;
    if (trace_snd)
        printf("[snd voice=%u off]\n", voice);
    snd_sum(voice);
    snd_sum(0);
}

uint32_t snd_checksum(void) { return ((uint32_t)snd_sum2 << 16) | snd_sum1; }

/* the background queue, as src/hal/x16/sndirq.s plays it each VSYNC; the
   interrupt's register writes are not in the checksum on either build */
#define BGQ_SIZE 16
static uint16_t bgq_hz[BGQ_SIZE], bgq_ticks[BGQ_SIZE];
static uint8_t bgq_head, bgq_tail;
static uint16_t bg_ticks;
static bool bg_busy;

bool snd_bg_add(uint16_t hz, uint16_t ticks)
{
    uint8_t next = (uint8_t)((bgq_tail + 1) % BGQ_SIZE);
    if (next == bgq_head)
        return false;
    bgq_hz[bgq_tail] = hz;
    bgq_ticks[bgq_tail] = ticks;
    bgq_tail = next;
    return true;
}

bool snd_bg_busy(void) { return bgq_head != bgq_tail || bg_busy; }

/* BGPLAY's queue, the same way */
static uint8_t fmq_kc[FM_BG_QUEUE];
static uint16_t fmq_ticks[FM_BG_QUEUE];
static uint8_t fmq_head, fmq_tail;
static uint16_t fm_ticks;
static bool fm_busy;

bool fm_bg_add(uint8_t kc, uint16_t ticks)
{
    uint8_t next = (uint8_t)((fmq_tail + 1) % FM_BG_QUEUE);
    if (next == fmq_head)
        return false;
    fmq_kc[fmq_tail] = kc;
    fmq_ticks[fmq_tail] = ticks;
    fmq_tail = next;
    return true;
}

bool fm_bg_busy(void) { return fmq_head != fmq_tail || fm_busy; }

volatile uint8_t fm_chosen;

void fm_bg_patch(uint8_t patch)
{
    if (trace_snd)
        printf("[fmbg patch %u]\n", patch);
}

static void fm_bg_tick(void)
{
    if (fm_ticks && --fm_ticks)
        return;
    if (fmq_head != fmq_tail) {
        if (trace_snd) {
            if (fmq_kc[fmq_head] == FM_REST)
                printf("[fmbg rest ticks=%u]\n", fmq_ticks[fmq_head]);
            else
                printf("[fmbg kc=%02X ticks=%u]\n", fmq_kc[fmq_head], fmq_ticks[fmq_head]);
        }
        fm_ticks = fmq_ticks[fmq_head];
        fm_busy = true;
        fmq_head = (uint8_t)((fmq_head + 1) % FM_BG_QUEUE);
    } else if (fm_busy) {
        if (trace_snd)
            printf("[fmbg off]\n");
        fm_busy = false;
    }
}

/* the sound engine's voices, as src/hal/x16/voiceirq.s steps them each
   VSYNC (the same arithmetic, so the levels agree); the checksum has
   the writes the X16's C side makes (voices.c), not the task's */
static uint8_t v_phase[VOICES], v_peak[VOICES], v_sus[VOICES], v_last[VOICES];
static uint8_t fv_state[FM_VOICES];   /* the FM voices (below) */
static uint16_t fv_tk[FM_VOICES];
/* the FM voices' attenuation: SETVOLUME's, and the carriers' now (as
   x16/voices.c's fm_att, fm_cur: a song's note may have its own) */
static uint8_t fm_att[FM_VOICES], fm_cur[FM_VOICES];
/* FADE, as x16/voices.c: a voice's note is the song's; an FM note's own
   attenuation; the fade fm_fade last saw */
static uint8_t v_song[VOICES], fm_song[FM_VOICES], fm_na[FM_VOICES], f_last;
static void wob_put(uint8_t ch);   /* SETVIBRATO's (below) */

/* an FM note's attenuation a, with the fade if the song's (voiceirq.s
   fm_set) */
static void fm_set(uint8_t ch, uint8_t a)
{
    if (a != 0x7F && fm_song[ch]) {
        a = (uint8_t)(a + sg_fade);
        if (a > 0x7F)
            a = 0x7F;
    }
    fm_cur[ch] = a;
}
static uint8_t v_pan[VOICES] = {
    0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0,
    0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0};
static uint8_t v_wave[VOICES] = {
    0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F,
    0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F};
static uint16_t v_lvl[VOICES], v_ar[VOICES], v_dr[VOICES], v_rr[VOICES], v_tk[VOICES];
/* voice_shape's envelopes (as x16/voices.c's t_*) */
#define V16(x) {x, x, x, x, x, x, x, x, x, x, x, x, x, x, x, x}
static uint8_t t_peak[VOICES] = V16(63), t_sus[VOICES] = V16(63);
static uint16_t t_ar[VOICES] = V16(VOICE_NOW), t_dr[VOICES] = V16(VOICE_NOW),
    t_rr[VOICES] = V16(VOICE_NOW);

static void put_wave(uint8_t v)
{
    snd_sum(v);
    snd_sum(v_wave[v]);
    if (trace_snd)
        printf("[voice %u wave=%02X]\n", v + 1, v_wave[v]);
}

void voice_wave(uint8_t v, uint8_t wave, uint8_t width)
{
    v_wave[v] = (uint8_t)(wave | (width & 0x3F));
    put_wave(v);
}

void voice_pan(uint8_t v, uint8_t pan)
{
    v_pan[v] = pan;
    v_last[v] = V_REWRITE;
}

void voice_shape(uint8_t v, uint8_t peak, uint8_t sustain, uint16_t attack,
                 uint16_t decay, uint16_t release)
{
    t_peak[v] = peak;
    t_sus[v] = sustain;
    t_ar[v] = attack;
    t_dr[v] = decay;
    t_rr[v] = release;
}

/* a note from voice v's envelope (NOTE's, and the song's: voice_event),
   d quieter (a song's step with a volume) */
static void v_go(uint8_t v, uint16_t freq, uint16_t ticks, uint8_t d)
{
    v_peak[v] = t_peak[v] > d ? (uint8_t)(t_peak[v] - d) : 0;
    v_sus[v] = t_sus[v] > d ? (uint8_t)(t_sus[v] - d) : 0;
    if (trace_snd)
        printf("[voice %u note freq=%u ticks=%u peak=%u sus=%u rates=%u,%u,%u]\n",
               v + 1, freq, ticks, v_peak[v], v_sus[v], t_ar[v], t_dr[v], t_rr[v]);
    v_ar[v] = t_ar[v];
    v_dr[v] = t_dr[v];
    v_rr[v] = t_rr[v];
    v_tk[v] = ticks;
    v_lvl[v] = 0;
    v_last[v] = V_REWRITE;
    v_phase[v] = 1;
}

void voice_start(uint8_t v, uint16_t freq, uint16_t ticks)
{
    v_go(v, freq, ticks, 0);
    v_song[v] = 0;
    snd_sum(v);
    snd_sum((uint8_t)freq);
    snd_sum((uint8_t)(freq >> 8));
    put_wave(v);
}

void voice_release(uint8_t v)
{
    if (v_phase[v] && v_phase[v] < 4) {
        v_tk[v] = 0;
        v_phase[v] = 4;
    }
}

bool voice_busy(uint8_t v) { return v_phase[v] != 0; }

bool voices_busy(void)
{
    if (sg_on)
        return true;
    for (uint8_t v = 0; v < VOICES; ++v)
        if (v_phase[v])
            return true;
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch)
        if (fv_state[ch])
            return true;
    return false;
}

uint8_t voice_level(uint8_t v)
{
    uint8_t l = v_phase[v] ? (uint8_t)(v_lvl[v] >> 8) : 0;
    if (v_song[v])
        l = l > sg_fade ? (uint8_t)(l - sg_fade) : 0;
    return l;
}

void voices_quiet(void)
{
    for (uint8_t v = 0; v < VOICES; ++v) {
        v_phase[v] = 0;
        v_lvl[v] = 0;
        v_tk[v] = 0;
        v_last[v] = 0;
    }
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch)
        fv_state[ch] = 0;
    sg_on = 0;   /* no song (prims/song.c) */
    sg_fade = 0;
}

/* the drum kit, as x16/voices.c and voiceirq.s (hal.h): the slots are
   only their drums here, as there's no ROM to copy them from */
volatile uint8_t kit_sg[KIT_SLOTS], kit_ch[KIT_CHANNELS] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
    kit_dirty, kit_mg[KIT_MAPS], kit_mv[KIT_MAPS], kit_mlo[KIT_MAPS], kit_mhi[KIT_MAPS];
void fmv_kit_copy(uint8_t s, uint8_t g)
{
    if (trace_snd)
        printf("[kit copies drum %u into slot %u]\n", g, s);
}

/* channel ch is Logo's again (x16/voices.c kit_back) */
static void kit_back(uint8_t ch)
{
    if (ch >= KIT_CHANNELS || !(kit_dirty & (1u << ch)))
        return;
    kit_dirty = (uint8_t)(kit_dirty & ~(1u << ch));
    kit_ch[ch] = 0xFF;
    fm_cur[ch] = fm_att[ch];
    if (trace_snd)
        printf("[voice %u instrument back]\n", VOICES + ch + 1);
}

/* voiceirq.s's k_*: the frames with notes counted, which frame hit each
   kit channel, the channel loaded last, the kit's last let go */
static uint8_t k_frame, kit_st[KIT_CHANNELS], k_rr, k_rel;
static uint32_t host_frames, k_seen = (uint32_t)-1;

void voice_event(uint8_t v, uint8_t lo, uint8_t hi, uint8_t d);

/* a kit note: drum g (voiceirq.s ekit) */
static void kit_note(uint8_t g, uint8_t d)
{
    for (uint8_t m = 0; m < KIT_MAPS; ++m)
        if (kit_mg[m] == g) {   /* SETDRUM's voice */
            voice_event(kit_mv[m], kit_mlo[m], kit_mhi[m], d);
            return;
        }
    uint8_t s = 0;
    while (s < KIT_SLOTS && kit_sg[s] != g)
        ++s;
    if (s == KIT_SLOTS)
        return;
    int8_t c = KIT_CHANNELS - 1;
    while (c >= 0 && !((kit_pool >> c & 1) && kit_ch[c] == s))
        --c;
    if (c < 0) {   /* load it onto the next channel not hit this frame */
        uint8_t x = k_rr, n = KIT_CHANNELS;
        for (;;) {
            if (++x == KIT_CHANNELS)
                x = 0;
            if ((kit_pool >> x & 1) && kit_st[x] != k_frame)
                break;
            if (--n == 0)
                return;
        }
        k_rr = x;
        c = (int8_t)x;
        kit_ch[c] = s;
        kit_dirty |= (uint8_t)(1u << c);
        fm_cur[c] = 0xFF;
        if (trace_snd)
            printf("[voice %u loads drum %u]\n", VOICES + c + 1, g);
    }
    kit_st[c] = k_frame;
    fv_state[c] = 2;
    fm_na[c] = d;
    fm_song[c] = 1;
    fm_set((uint8_t)c, d);
    if (trace_snd)
        printf("[voice %u drum %u atten=%u]\n", VOICES + c + 1, g, fm_cur[c]);
}

/* the kit let go of (ekrel), once a frame */
static void kit_off(uint8_t d)
{
    if (k_rel == k_frame)
        return;
    k_rel = k_frame;
    for (uint8_t c = 0; c < KIT_CHANNELS; ++c)
        if (kit_ch[c] != 0xFF && fv_state[c]) {
            fv_state[c] = 0;
            if (trace_snd)
                printf("[voice %u fm off]\n", VOICES + c + 1);
        }
    for (uint8_t m = 0; m < KIT_MAPS; ++m)
        if (kit_mg[m])
            voice_event((uint8_t)(kit_mv[m] | 0x80), 0, 0, d);
}

/* a song's note (song.c song_tick, or MUTE ...): as x16/voiceirq.s's
   events, at once; not in the checksum, as there */
void voice_event(uint8_t v, uint8_t lo, uint8_t hi, uint8_t d)
{
    if (k_seen != host_frames) {   /* the frame's first: as voiceirq.s */
        k_seen = host_frames;
        ++k_frame;
    }
    uint8_t r = v & 0x80;
    v &= 0x7F;
    if (v == KIT_V) {
        if (r)
            kit_off(d);
        else
            kit_note(lo, d);
    } else if (v >= VOICES) {
        uint8_t ch = (uint8_t)(v - VOICES);
        if (!r) {   /* as voiceirq.s: the voice's attenuation + d */
            fm_na[ch] = fm_att[ch] == 0x7F ? 0x7F : (uint8_t)(fm_att[ch] + d);
            fm_song[ch] = 1;
            fm_set(ch, fm_na[ch]);
        }
        if (trace_snd && (!r || fv_state[ch]))
            printf(r ? "[voice %u fm off]\n" : "[voice %u fm kc=%02X kf=%02X atten=%u]\n", v + 1, lo,
                   hi & 0xFC, fm_cur[ch]);
        fv_state[ch] = r ? 0 : 2;
    } else if (r && d == 0xFF) {   /* cut: FADE's end */
        v_phase[v] = 0;
        v_lvl[v] = 0;
    } else if (r) {
        voice_release(v);
    } else {
        v_go(v, (uint16_t)(lo | hi << 8), 0, d);
        v_song[v] = 1;
    }
}

/* the FM voices: as x16/voices.c (state 0 free, 1 timed, 2 held), the
   note's end counted down by voice_tick as voiceirq.s does */
void fmv_instrument(uint8_t ch, uint8_t patch)
{
    kit_back(ch);
    if (trace_snd)
        printf("[voice %u instrument %u]\n", VOICES + ch + 1, patch);
    fm_cur[ch] = fm_att[ch];
    wob_put(ch);
}

uint8_t fmv_own[FM_PATCH_BYTES];

void fmv_own_load(uint8_t ch)
{
    kit_back(ch);
    if (trace_snd) {
        printf("[voice %u instrument", VOICES + ch + 1);
        for (uint8_t k = 0; k < FM_PATCH_BYTES; ++k)
            printf(" %02X", fmv_own[k]);
        printf("]\n");
    }
    fm_cur[ch] = fm_att[ch];
    wob_put(ch);
}

void fmv_volume(uint8_t ch, uint8_t volume)
{
    kit_back(ch);
    fm_att[ch] = fm_cur[ch] = volume ? (uint8_t)(63 - volume) : 0x7F;
    if (trace_snd)
        printf("[voice %u atten=%u]\n", VOICES + ch + 1, fm_att[ch]);
}

/* as x16/voices.c: a channel with a kit's drum that the new song gives
   a track gets its instrument back */
void fmv_levels(void)
{
    for (uint8_t ch = 0; ch < KIT_CHANNELS; ++ch)
        if ((kit_dirty & (1u << ch)) && !(kit_pool & (1u << ch)))
            kit_back(ch);
}

uint8_t fmv_level(uint8_t ch)
{
    return fv_state[ch] ? (uint8_t)(fm_cur[ch] >= 63 ? 0 : 63 - fm_cur[ch]) : 0;
}

/* the LFO, as x16/voices.c: the registers it writes, summed as its
   test build reads them back */
static uint8_t wob[FM_VOICES];
static bool wob_on;

static void fm_sum_reg(uint8_t reg, uint8_t val)
{
    snd_sum(reg);
    snd_sum(val);
}

static void wob_put(uint8_t ch)
{
    if (trace_snd)
        printf("[voice %u vibrato=%u tremolo=%u]\n", VOICES + ch + 1, wob[ch] >> 4, wob[ch] & 3);
    fm_sum_reg((uint8_t)(0x38 + ch), wob[ch]);
}

static void wob_start(void)
{
    if (wob_on)
        return;
    wob_on = true;
    for (uint8_t ch = 0; ch < FM_VOICES; ++ch)
        wob_put(ch);
}

void fmv_lfo(uint8_t op, uint8_t a, uint8_t b)
{
    static const uint8_t lfrq[53] = FM_WOBBLE_LFRQ;
    if (op == FMV_PUT) {
        wob_put(a);
        return;
    }
    wob_start();
    if (op == FMV_WOBBLE) {
        if (trace_snd)
            printf("[lfo lfrq=%u wave=%u]\n", lfrq[a], b);
        fm_sum_reg(0x18, lfrq[a]);
        fm_sum_reg(0x1B, b);
        return;
    }
    wob[a] = op == FMV_TREMOLO ? (uint8_t)((wob[a] & 0x70) | b) : (uint8_t)((wob[a] & 3) | b << 4);
    wob_put(a);
}

void fmv_pan(uint8_t ch, uint8_t pan)
{
    kit_back(ch);
    if (trace_snd)
        printf("[voice %u pan=%u]\n", VOICES + ch + 1, pan >> 6);
}

void fmv_start(uint8_t ch, uint8_t midi, uint8_t frac, uint16_t ticks)
{
    kit_back(ch);
    if (trace_snd)
        printf("[voice %u fm note=%u frac=%u ticks=%u]\n", VOICES + ch + 1, midi, frac, ticks);
    fv_tk[ch] = ticks;
    fv_state[ch] = ticks ? 1 : 2;
    fm_cur[ch] = fm_att[ch];   /* as x16/voices.c puts it back */
    fm_song[ch] = 0;
    /* the YM2151's key code and fraction, as the X16's checksum reads
       them back: octave (C# to the next C) and note code */
    static const uint8_t code[12] = {0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13, 14};
    snd_sum((uint8_t)(VOICES + ch));
    snd_sum((uint8_t)(((midi - 13) / 12) << 4 | code[(midi - 13) % 12]));
    snd_sum((uint8_t)(frac << 2));
}

void fmv_release(uint8_t ch)
{
    if (trace_snd && fv_state[ch])
        printf("[voice %u fm off]\n", VOICES + ch + 1);
    fv_state[ch] = 0;
}

bool fmv_busy(uint8_t ch) { return fv_state[ch] != 0; }

static void voice_tick(void)
{
    if (sg_fade != f_last) {   /* the song's FM notes sounding: faded */
        f_last = sg_fade;
        for (uint8_t ch = 0; ch < FM_VOICES; ++ch)
            if (fm_song[ch] && fv_state[ch])
                fm_set(ch, fm_na[ch]);
    }
    for (int8_t ch = FM_VOICES - 1; ch >= 0; --ch)
        if (fv_state[ch] == 1 && --fv_tk[ch] == 0) {
            fv_state[ch] = 0;
            if (trace_snd)
                printf("[voice %u fm off]\n", VOICES + ch + 1);
        }
    for (int8_t v = VOICES - 1; v >= 0; --v) {
        uint8_t out;
        if (!v_phase[v]) {
            if (!v_last[v])
                continue;
            out = 0;
        } else {
            if (v_tk[v] && --v_tk[v] == 0)
                v_phase[v] = 4;
            uint32_t l = v_lvl[v];
            switch (v_phase[v]) {
            case 1:
                l += v_ar[v];
                if ((l >> 8) >= v_peak[v]) {
                    l = (uint32_t)v_peak[v] << 8;
                    v_phase[v] = 2;
                }
                break;
            case 2:
                if (l < v_dr[v] || ((l - v_dr[v]) >> 8) < v_sus[v]) {
                    l = (uint32_t)v_sus[v] << 8;
                    v_phase[v] = 3;
                } else {
                    l -= v_dr[v];
                }
                break;
            case 4:
                if (l <= v_rr[v]) {
                    l = 0;
                    v_phase[v] = 0;
                } else {
                    l -= v_rr[v];
                }
                break;
            }
            v_lvl[v] = (uint16_t)l;
            uint8_t lv = (uint8_t)(l >> 8);
            if (v_song[v])   /* less the fade */
                lv = lv > sg_fade ? (uint8_t)(lv - sg_fade) : 0;
            out = v_phase[v] ? (uint8_t)(v_pan[v] | lv) : 0;
        }
        if (out != v_last[v]) {
            v_last[v] = out;
            if (trace_snd)
                printf("[voice %u vol=%u]\n", v + 1, out & 0x3F);
        }
    }
}

void snd_quiet(void)
{
    voices_quiet();
    fmq_head = fmq_tail;
    fm_ticks = 0;
    fm_busy = false;
    bgq_head = bgq_tail;
    bg_ticks = 0;
    bg_busy = false;
    snd_off(SND_BG_VOICE);
}

static void snd_bg_tick(void)
{
    ++host_frames;
    song_tick();   /* before the voices, as on the X16 */
    voice_tick();
    fm_bg_tick();
    if (bg_ticks && --bg_ticks)
        return;
    if (bgq_head != bgq_tail) {
        if (trace_snd)
            printf("[bg hz=%u ticks=%u]\n", bgq_hz[bgq_head], bgq_ticks[bgq_head]);
        bg_ticks = bgq_ticks[bgq_head];
        bg_busy = true;
        bgq_head = (uint8_t)((bgq_head + 1) % BGQ_SIZE);
    } else if (bg_busy) {
        if (trace_snd)
            printf("[bg off]\n");
        bg_busy = false;
    }
}

/* ---- the editor's screen ---------------------------------------------- */
/* kept in memory only; LOGO_EDSCREEN=1 prints it when the editor closes
   (to stderr, for looking at by hand; the tests check what EDIT did) */
static char ed_cells[ED_ROWS][ED_COLS];

void ed_screen(bool on)
{
    if (on || !getenv("LOGO_EDSCREEN"))
        return;
    for (int y = 0; y < ED_ROWS; ++y) {
        int n = ED_COLS;
        while (n > 0 && ed_cells[y][n - 1] == ' ')
            --n;
        fprintf(stderr, "|%.*s\n", n, ed_cells[y]);
    }
}

void ed_row(uint8_t y, const char *s, uint8_t n, bool reverse)
{
    (void)reverse;
    for (uint8_t x = 0; x < ED_COLS; ++x)
        ed_cells[y][x] = x < n ? s[x] : ' ';
}

void ed_cursor(uint8_t x, uint8_t y, bool on) { (void)x, (void)y, (void)on; }

/* ---- platform info --------------------------------------------------- */
const char *hal_platform_name(void) { return "HOST"; }

bool hal_vera_version(uint8_t *major, uint8_t *minor, uint8_t *patch)
{
    *major = *minor = *patch = 0;
    return false;
}
