/* sys5.c — the Forth prototype's fifth system bank: the File Access word
   set, numbered from S5_FIRST. Compiled code reaches these words through
   f_sys, the interpreter through main.c's sys5_far.

   Files go through the KERNAL and CMDR-DOS (the SD card, or the host
   folder in x16emu), as Logo's src/hal/x16/file.c and filepos.c do: the
   DOS details here follow those (to share as one x16-kit module later,
   docs/MODULES.md). A fileid is the file's logical file number, FIRST_LFN
   to FIRST_LFN + NFILES - 1 (4-9, as Logo's; inside Logo the two share
   them, each taking a number the other hasn't open: fsys.h
   LFN_TAKEN_ELSEWHERE, file.c's fopen_b); the test build's TEST.IN
   is 2, the drive's command channel 15. Every read or write selects the
   file's channel (CHKIN / CHKOUT ... CLRCHN), so open files don't get in
   each other's way, nor the test input.

   - R/O opens the name as it is; W/O and R/W open ",S,M" (read and
     write), after checking the file is there (",S,M" would make it);
     CREATE-FILE opens "@:name,S,W" (replacing it), and for R/W opens it
     again ",S,M".
   - Lines end at LF, CR or CR LF; WRITE-LINE ends one with LF.
   - CMDR-DOS closes a file's channel once its last byte has been read,
     so a file read to its end is opened again (its name and fam are
     kept) before its position is told or set. "T" ch on the command
     channel answers "07,pppppppp ssssssss,00,00" (position and size in
     hex), "P" ch p0 p1 p2 p3 sets the position.
   - An ior is 0, or Forth 2012's -38 (no such file) or -37 (any other
     file error).
   - A file opened ",S,M" doesn't reliably say when it gives its last
     byte, so each read from one first asks the drive how far its end is
     (left_of); a read-only file's READST is enough.
   - RESIZE-FILE (resize): CMDR-DOS can't change a file's length, so 0s
     are written at the end, or the start is copied to a new file that
     takes the old one's name.
   - INCLUDE-FILE reads each line into tib and interprets it under a
     frame of its own (f_guard), as EVALUATE does: on an error the file
     is closed and the calling input put back before the error goes on.
     SOURCE-ID is the fileid meanwhile, and REFILL reads its next line
     (main.c's refill, through file_refill here). */
#pragma clang section text = ".fsys5.text" rodata = ".fsys5.rodata"

#include <cbm.h>
#include <stdint.h>

#include "../../x16-kit/banks/banks.h"
#include "forth.h"
#include "fsys.h"

#define CMD_LFN 15
#define DRIVE 8

#define IOR_IO 0xFFDB     /* -37 */
#define IOR_NOFILE 0xFFDA /* -38 */

#define FAM_R 1           /* R/O W/O R/W are 1 2 3 (sys2.c's constants) */
#define FAM_W 2

/* what each open file is (index h: fileid - FIRST_LFN) */
uint8_t f_open[NFILES]; /* resident: sys2.c's INCLUDE closes files too */
static uint8_t f_eof[NFILES] __attribute__((section(".fsys5.data"))), f_cr[NFILES] __attribute__((section(".fsys5.data"))),
    f_fam[NFILES] __attribute__((section(".fsys5.data"))); /* (this bank's data: only this file uses them) */
/* each file's position, counted as it is read (so SAVE-INPUT needs no
   drive command); set by opening and seeking */
static uint32_t f_pos[NFILES] __attribute__((section(".fsys5.data")));
uint32_t line_pos; /* where the line being included starts (sys2.c keeps it) */
/* each file's path, to open it again, is the program's (fsys.h
   fname_keep, fname_get): up to FNAME_MAX characters each */

static void d_poke16(uint16_t a, uint16_t v)
{
    d_poke(a, (uint8_t)v);
    d_poke(a + 1, (uint8_t)(v >> 8));
}

/* a double on the data stack: high cell on top */
static uint32_t pop_ud(void)
{
    uint16_t hi = pop();
    return (uint32_t)hi << 16 | pop();
}

static void push_ud(uint32_t u)
{
    push((uint16_t)u);
    push((uint16_t)(u >> 16));
}

/* the open file with this fileid, or -1 */
static int8_t slot(uint16_t fid)
{
    uint16_t h = fid - FIRST_LFN;
    return h < NFILES && f_open[h] ? (int8_t)h : -1;
}

/* the drive's status code (00 OK, 62 file not found, ...; 99: no drive),
   reading its whole message */
static uint8_t dos_status(void)
{
    uint8_t code;
    cbm_k_setnam("");
    cbm_k_setlfs(CMD_LFN, DRIVE, 15);
    if (cbm_k_open())
        return 99;
    cbm_k_chkin(CMD_LFN);
    code = (uint8_t)((cbm_k_chrin() - '0') * 10);
    code = (uint8_t)(code + (cbm_k_chrin() - '0'));
    while (!(cbm_k_readst() & 0x40) && cbm_k_chrin() != 0x0D)
        ;
    cbm_k_clrch();
    cbm_k_close(CMD_LFN);
    return code;
}

/* send a command (n bytes, binary allowed) and read the answer into
   reply (max - 1 characters at most); its status code, 99 if none */
static uint8_t dos_send(const uint8_t *cmd, uint8_t n, char *reply, uint8_t max)
{
    uint8_t k = 0, c;
    cbm_k_setnam("");
    cbm_k_setlfs(CMD_LFN, DRIVE, 15);
    if (cbm_k_open())
        return 99;
    cbm_k_chkout(CMD_LFN);
    for (c = 0; c < n; c++)
        cbm_k_ciout(cmd[c]);
    cbm_k_clrch();
    cbm_k_chkin(CMD_LFN);
    for (;;) {
        c = cbm_k_chrin();
        if (c == 0x0D || (cbm_k_readst() & ~0x40))
            break;
        if (k + 1 < max)
            reply[k++] = (char)c;
        if (cbm_k_readst() & 0x40)
            break;
    }
    reply[k] = 0;
    cbm_k_clrch();
    cbm_k_close(CMD_LFN);
    return k < 2 ? 99 : (uint8_t)((reply[0] - '0') * 10 + (reply[1] - '0'));
}

static uint16_t ior_of(uint8_t status) { return status == 62 ? IOR_NOFILE : IOR_IO; }

/* a name from Forth (a, u: any memory) into nm with `pre` before it, 0
   ended; the length, or 0 if it doesn't fit */
/* the DOS string pre (a command: "@:", "S:", "R:"), the folder names
   are taken in (fsys.h fname_prefix: inside Logo, SETPREFIX's) unless
   the name starts with /, and the name (a u, in data space) at nm, in
   f_namebuf; its length, 0 if the path passes FNAME_MAX or the string,
   with room for ",S,W", the buffer */
static uint8_t take_name(uint16_t a, uint16_t u, const char *pre, char *nm)
{
    uint8_t n = 0, k, p;
    if (!u || u > FNAME_MAX)
        return 0;
    while (*pre)
        nm[n++] = *pre++;
    p = d_peek(a) == '/' ? 0 : fname_prefix(nm + n);
    if (p + u > FNAME_MAX || (uint16_t)(nm - f_namebuf) + n + p + u + 5 > F_NAMEBUF_SIZE)
        return 0;
    n += p;
    for (k = 0; k < (uint8_t)u; k++)
        nm[n++] = (char)d_peek(a + k);
    nm[n] = 0;
    return n;
}

static void add_suffix(char *nm, uint8_t n, char mode)
{
    nm[n++] = ',';
    nm[n++] = 'S';
    nm[n++] = ',';
    nm[n++] = mode;
    nm[n] = 0;
}

/* open lfn as nm; its status code (under 20: it worked) */
static uint8_t open_lfn(uint8_t lfn, const char *nm)
{
    uint8_t st;
    cbm_k_setnam(nm);
    cbm_k_setlfs(lfn, DRIVE, lfn);
    if (cbm_k_open()) {
        cbm_k_close(lfn);
        return 99;
    }
    st = dos_status();
    if (st >= 20)
        cbm_k_close(lfn);
    return st;
}

/* is the file called nm there? (opened to read, then closed) */
static uint8_t exists(const char *nm)
{
    if (open_lfn(CMD_LFN - 1, nm) >= 20)
        return 0;
    cbm_k_close(CMD_LFN - 1);
    return 1;
}

/* file h opened again (after the drive closed it at its end), in its
   mode; 0 if it worked */
static uint8_t reopen(int8_t h)
{
    char *nm = f_namebuf;
    uint8_t lfn = FIRST_LFN + h, n;
    cbm_k_close(lfn);
    n = fname_get(h, nm);
    if (f_fam[h] != FAM_R)
        add_suffix(nm, n, 'M');
    if (open_lfn(lfn, nm) >= 20) {
        f_open[h] = 0;
        return 1;
    }
    f_eof[h] = f_cr[h] = 0;
    f_pos[h] = 0;
    return 0;
}

/* OPEN-FILE and CREATE-FILE ( a u fam -- fileid ior ) */
static void open_file(uint8_t create)
{
    char *nm = f_namebuf;
    uint8_t fam = (uint8_t)pop() & 3, n, h, st;
    uint8_t at = create ? 2 : 0; /* where the path starts: after "@:" */
    uint16_t u = pop(), a = pop();
    for (h = 0; h < NFILES && (f_open[h] || LFN_TAKEN_ELSEWHERE(h)); h++)
        ;
    n = take_name(a, u, create ? "@:" : "", nm);
    if (h == NFILES || !n || !fam) {
        push(0);
        push(IOR_IO);
        return;
    }
    if (create) {
        add_suffix(nm, n, 'W');
    } else if (fam != FAM_R) {
        if (!exists(nm)) {
            push(0);
            push(IOR_NOFILE);
            return;
        }
        add_suffix(nm, n, 'M');
    }
    n -= at; /* the path's length */
    st = open_lfn(FIRST_LFN + h, nm);
    if (st < 20 && create && fam != FAM_R) { /* R/W: read and write */
        cbm_k_close(FIRST_LFN + h);
        take_name(a, u, "", nm);
        add_suffix(nm, n, 'M');
        st = open_lfn(FIRST_LFN + h, nm);
        at = 0;
    }
    if (st >= 20) {
        push(0);
        push(ior_of(st));
        return;
    }
    fname_keep(h, nm + at, n);
    f_open[h] = 1;
    f_eof[h] = f_cr[h] = 0;
    f_pos[h] = 0;
    f_fam[h] = fam;
    push(FIRST_LFN + h);
    push(0);
}

/* "T": file h's position and size, as the drive says them; 0 if it
   answered. "07,pppppppp ssssssss": each number 8 hex digits, the high
   byte first, built a byte at a time (32-bit shifts are costly here). */
static uint8_t hex2(const char *s)
{
    uint8_t v = 0, k, c;
    for (k = 0; k < 2; k++) {
        c = (uint8_t)s[k];
        v = (uint8_t)(v << 4 | (c <= '9' ? c - '0' : (c & 0x5F) - 'A' + 10));
    }
    return v;
}

static uint8_t ask_tell(int8_t h, uint32_t *pos, uint32_t *size)
{
    uint8_t cmd[2], k;
    char r[32];
    uint8_t *p = (uint8_t *)pos, *z = (uint8_t *)size; /* little-endian */
    cmd[0] = 'T';
    cmd[1] = FIRST_LFN + h;
    if (dos_send(cmd, 2, r, sizeof r) != 7)
        return 1;
    for (k = 0; k < 4; k++) {
        p[3 - k] = hex2(r + 3 + 2 * k);
        z[3 - k] = hex2(r + 12 + 2 * k);
    }
    return 0;
}

/* "P": file h's position set; 0 if it worked */
static uint8_t ask_seek(int8_t h, uint32_t pos)
{
    uint8_t cmd[6];
    char r[32];
    cmd[0] = 'P';
    cmd[1] = FIRST_LFN + h;
    cmd[2] = (uint8_t)pos;
    cmd[3] = (uint8_t)(pos >> 8);
    cmd[4] = (uint8_t)(pos >> 16);
    cmd[5] = (uint8_t)(pos >> 24);
    return dos_send(cmd, 6, r, sizeof r) >= 20;
}

/* FILE-POSITION and FILE-SIZE. A file read to its end may have had its
   channel closed by the drive: then it is opened again and put back at
   its end, which is its position (as Logo's filepos.c). */
static uint16_t tell(int8_t h, uint32_t *pos, uint32_t *size)
{
    if (f_eof[h]) {
        if (reopen(h) || ask_tell(h, pos, size) || ask_seek(h, *size))
            return IOR_IO;
        f_eof[h] = 1; /* still nothing to read */
        *pos = f_pos[h] = *size;
        return 0;
    }
    return ask_tell(h, pos, size) ? IOR_IO : 0;
}

/* REPOSITION-FILE: at or past the end, nothing is left to read (the
   ROM's DOS would give a stray byte there) */
static uint16_t seek(int8_t h, uint32_t pos)
{
    uint32_t p, size;
    if ((f_eof[h] && reopen(h)) || ask_seek(h, pos) || ask_tell(h, &p, &size))
        return IOR_IO;
    f_eof[h] = pos >= size;
    f_cr[h] = 0;
    f_pos[h] = pos;
    return 0;
}

/* How many bytes a read may take. A file opened read-only says when it
   has given its last byte (READST), so it needn't be asked; one opened
   ",S,M" doesn't reliably, so the drive is asked how far the end is. */
static uint16_t left_of(int8_t h)
{
    uint32_t pos, size;
    if (f_eof[h])
        return 0;
    if (f_fam[h] == FAM_R)
        return 0xFFFF;
    if (ask_tell(h, &pos, &size) || pos >= size) {
        f_eof[h] = 1;
        return 0;
    }
    return size - pos > 0xFFFF ? 0xFFFF : (uint16_t)(size - pos);
}

/* the next byte of file h (its channel the input), -1 if none; *left
   counts down what left_of allowed */
static int16_t next_byte(int8_t h, uint16_t *left)
{
    uint8_t c, st;
    if (f_eof[h] || !*left) {
        f_eof[h] = 1;
        return -1;
    }
    --*left;
    f_pos[h]++;
    c = cbm_k_chrin();
    st = cbm_k_readst();
    if (st & ~0x40) {
        f_eof[h] = 1;
        return -1;
    }
    if (st & 0x40) /* that was the last byte */
        f_eof[h] = 1;
    return c;
}

/* READ-LINE's work: up to max bytes of a line of file h to a (any
   memory), without its end; *got 1 if a line (even empty) was read, 0
   at the end of the file. The length. */
static uint16_t read_line_h(int8_t h, uint16_t a, uint16_t max, uint8_t *got)
{
    uint16_t n = 0, left = left_of(h);
    int16_t c;
    *got = !f_eof[h] && left; /* with no room, still a line if one is there */
    cbm_k_chkin(FIRST_LFN + h);
    while (n < max) {
        c = next_byte(h, &left);
        if (c < 0) {
            if (!n)
                *got = 0;
            break;
        }
        *got = 1;
        if (c == '\n' && f_cr[h]) { /* the LF of a CR LF */
            f_cr[h] = 0;
            *got = 0;
            line_pos = f_pos[h]; /* the line starts after it */
            continue;
        }
        f_cr[h] = c == '\r';
        if (c == '\r' || c == '\n')
            break;
        d_poke(a + n++, (uint8_t)c);
    }
    if (n)
        *got = 1;
    cbm_k_clrch();
    return n;
}

/* RESIZE-FILE. CMDR-DOS can't change a file's length, so: longer, 0s
   are written at its end; shorter, its first `len` bytes are copied to
   FORTH.TMP, then back over it (2026-12-31: not FORTH.TMP renamed to
   its name, as the file may be in another folder, and "R:path=path"
   for two long paths passes the DOS's 255 characters), and FORTH.TMP
   is erased. Either way the position is kept (or is the new end, if
   that is before it). */
#define TMP_NAME "FORTH.TMP"
#define SRC_LFN 13
#define DST_LFN 12

/* len bytes from SRC_LFN to DST_LFN, then both closed */
static void copy_len(uint32_t len)
{
    uint32_t n;
    uint8_t buf[32], k, q;
    for (n = 0; n < len; n += q) {
        q = len - n > sizeof buf ? sizeof buf : (uint8_t)(len - n);
        cbm_k_chkin(SRC_LFN);
        for (k = 0; k < q; k++)
            buf[k] = cbm_k_chrin();
        cbm_k_clrch();
        cbm_k_chkout(DST_LFN);
        for (k = 0; k < q; k++)
            cbm_k_ciout(buf[k]);
        cbm_k_clrch();
    }
    cbm_k_close(SRC_LFN);
    cbm_k_close(DST_LFN);
}

static uint16_t resize(int8_t h, uint32_t len)
{
    uint32_t pos, size, n;
    char *nm = f_namebuf, r[40];
    uint8_t k;
    if (tell(h, &pos, &size))
        return IOR_IO;
    if (len >= size) { /* longer: 0s at the end */
        if (ask_seek(h, size))
            return IOR_IO;
        cbm_k_chkout(FIRST_LFN + h);
        for (n = size; n < len; n++)
            cbm_k_ciout(0);
        cbm_k_clrch();
        return seek(h, pos);
    }
    /* shorter: the start to FORTH.TMP, then back over the file */
    cbm_k_close(FIRST_LFN + h);
    fname_get(h, nm);
    if (open_lfn(SRC_LFN, nm) >= 20)
        return IOR_IO;
    if (open_lfn(DST_LFN, "@:" TMP_NAME ",S,W") >= 20) {
        cbm_k_close(SRC_LFN);
        return IOR_IO;
    }
    copy_len(len);
    nm[0] = '@'; /* "@:path,S,W" */
    nm[1] = ':';
    k = fname_get(h, nm + 2);
    add_suffix(nm, 2 + k, 'W');
    if (open_lfn(DST_LFN, nm) >= 20)
        return IOR_IO;
    if (open_lfn(SRC_LFN, TMP_NAME) >= 20) {
        cbm_k_close(DST_LFN);
        return IOR_IO;
    }
    copy_len(len);
    if (dos_send((const uint8_t *)"S:" TMP_NAME, 2 + sizeof TMP_NAME - 1, r, sizeof r) >= 20)
        return IOR_IO;
    f_open[h] = 1;
    if (reopen(h))
        return IOR_IO;
    return seek(h, pos < len ? pos : len);
}

/* ---- INCLUDE-FILE ------------------------------------------------- */

/* REFILL while a file is being included: its next line into tib */
BANKED_ENTRY uint8_t file_refill(void)
{
    int8_t h = slot(src_id);
    uint8_t got;
    if (h < 0)
        return 0;
    line_pos = f_pos[h];
    tlen = (uint8_t)read_line_h(h, (uint16_t)(uintptr_t)tib, TIBMAX - 1, &got);
    tin = 0;
    return got;
}

/* RESTORE-INPUT in a file: back to the line that starts at pos, read
   again; 0 if that worked */
BANKED_ENTRY uint8_t file_restore(uint32_t pos)
{
    int8_t h = slot(src_id);
    if (h < 0 || seek(h, pos))
        return 1;
    return !file_refill();
}

BANKED_ENTRY void sys_dispatch5(uint8_t id)
{
    int8_t h;
    uint16_t v, a, u;
    uint32_t pos, size;
    switch (id) {
    case S_FARALLOT: /* far memory's (far17.c) */
    case S_FARUNUSED:
        b_far_word(id);
        break;
    case S_FAST:   /* data from here on in the fast area (ordinary RAM) */
    case S_BANKED: /* ... or back in data space */
        if (dp_fast != (id == S_FAST)) {
            v = dp;
            dp = dp_other;
            dp_other = v;
            dp_fast = id == S_FAST;
        }
        break;
    case S_OPENFILE:
    case S_CREATEFILE:
        open_file(id == S_CREATEFILE);
        break;
    case S_CLOSEFILE: /* ( fileid -- ior ) */
        h = slot(pop());
        if (h < 0) {
            push(IOR_IO);
            break;
        }
        cbm_k_close(FIRST_LFN + h);
        f_open[h] = 0;
        push(dos_status() >= 20 ? IOR_IO : 0);
        break;
    case S_READFILE: { /* ( a u fileid -- u2 ior ) */
        int16_t c;
        h = slot(pop());
        u = pop();
        a = pop();
        if (h < 0 || !(f_fam[h] & FAM_R)) {
            push(0);
            push(IOR_IO);
            break;
        }
        {
            uint16_t left = left_of(h);
            cbm_k_chkin(FIRST_LFN + h);
            for (v = 0; v < u && (c = next_byte(h, &left)) >= 0; v++)
                d_poke(a + v, (uint8_t)c);
            cbm_k_clrch();
        }
        push(v);
        push(0);
        break;
    }
    case S_READLINE: { /* ( a u fileid -- u2 flag ior ) */
        uint8_t got;
        h = slot(pop());
        u = pop();
        a = pop();
        if (h < 0 || !(f_fam[h] & FAM_R)) {
            push(0);
            push(0);
            push(IOR_IO);
            break;
        }
        v = read_line_h(h, a, u, &got);
        push(v);
        push(got ? 0xFFFF : 0);
        push(0);
        break;
    }
    case S_WRITEFILE:   /* ( a u fileid -- ior ) */
    case S_WRITELINE: {
        uint8_t bad;
        h = slot(pop());
        u = pop();
        a = pop();
        if (h < 0 || !(f_fam[h] & FAM_W)) {
            push(IOR_IO);
            break;
        }
        /* CIOUT, as Logo's file.c: straight to the drive (CHROUT would
           also be echoed by x16emu's -echo, which the tests read) */
        cbm_k_chkout(FIRST_LFN + h);
        for (v = 0; v < u; v++)
            cbm_k_ciout(d_peek(a + v));
        if (id == S_WRITELINE)
            cbm_k_ciout('\n');
        bad = cbm_k_readst() & ~0x40;
        cbm_k_clrch();
        push(bad ? IOR_IO : 0);
        break;
    }
    case S_FILEPOSITION: /* ( fileid -- ud ior ) */
    case S_FILESIZE:
        h = slot(pop());
        v = h < 0 ? IOR_IO : tell(h, &pos, &size);
        if (v)
            pos = size = 0;
        push_ud(id == S_FILESIZE ? size : pos);
        push(v);
        break;
    case S_REPOSITIONFILE: /* ( ud fileid -- ior ) */
    case S_RESIZEFILE:
        h = slot(pop());
        pos = pop_ud();
        push(h < 0 ? IOR_IO : id == S_RESIZEFILE ? resize(h, pos) : seek(h, pos));
        break;
    case S_DELETEFILE: { /* ( a u -- ior ) */
        char *nm = f_namebuf, r[40];
        uint8_t n;
        u = pop();
        a = pop();
        n = take_name(a, u, "S:", nm);
        /* 01 "files scratched", 62 not there (the count of files after
           it isn't to be trusted: x16emu's host folder says 00) */
        v = n ? dos_send((const uint8_t *)nm, n, r, sizeof r) : 99;
        push(v < 20 ? 0 : ior_of((uint8_t)v));
        break;
    }
    case S_RENAMEFILE: { /* ( a1 u1 a2 u2 -- ior ): R:new=old, both
                            paths in full (the DOS looks for old in the
                            current folder otherwise), 255 in all */
        char *nm = f_namebuf, r[40];
        uint8_t n, m;
        uint16_t u2 = pop(), a2 = pop();
        u = pop();
        a = pop();
        n = take_name(a2, u2, "R:", nm);
        if (n) {
            nm[n] = '=';
            m = take_name(a, u, "", nm + n + 1);
            n = m ? n + 1 + m : 0;
        }
        push(n && dos_send((const uint8_t *)nm, n, r, sizeof r) < 20 ? 0 : IOR_IO);
        break;
    }
    case S_FILESTATUS: { /* ( a u -- x ior ) */
        char *nm = f_namebuf;
        u = pop();
        a = pop();
        push(0);
        push(take_name(a, u, "", nm) && exists(nm) ? 0 : IOR_NOFILE);
        break;
    }
    case S_FLUSHFILE: /* ( fileid -- ior ): writes go to the drive at once */
        push(slot(pop()) < 0 ? IOR_IO : 0);
        break;
    /* (INCLUDE-FILE INCLUDED INCLUDE REQUIRED REQUIRE are bank 2's,
       sys2.c: they open files and read lines through this bank) */
    }
}
