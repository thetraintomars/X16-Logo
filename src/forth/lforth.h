/* lforth.h — between lforth.c (resident), lforth31.c (bank 31) and
   lforth28.c (bank 28) */
#ifndef LFORTH_H
#define LFORTH_H
#include "core/obj.h"

/* lf_op's numbers: the primitives */
enum { LF_FORTH, LF_DEFINE, LF_CALL, LF_XT, LF_LOAD };
obj lf_op_b(uint8_t op);
obj lf_fast_b(obj p, obj args);
obj lf_array_b(void);   /* FORTHARRAY (trial) */
extern uint8_t lf_n;    /* FORTH's text so far in tib (lf_put) */
void lf_put(char c);
extern int8_t lf_file;  /* FORTHLOAD's file (hal.h), -1 if none */
uint8_t lf_read_b(void);
void lf_x16_b(uint8_t id);
uint8_t lf_names_b(uint8_t op, uint8_t h, char *p, uint8_t n); /* file names (fsys.h) */
void la_word(uint8_t id);    /* Logo's arrays' words: lforth.c's stub into lforth28.c */
extern obj forth_fname[6];   /* Forth's open files' paths: GC roots (eval.c) */

#endif
