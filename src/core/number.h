/* number.h — Logo numbers: fixnums, boxed int32, and single floats. */
#ifndef NUMBER_H
#define NUMBER_H

#include "core/obj.h"

typedef struct {
    bool    isf;
    int32_t i;
    float   f;
} num;

bool    num_of(obj o, num *out);      /* numbers and numeric words */
obj     num_make(const num *n);
obj     num_from_i32(int32_t v);
obj     num_from_float(float f);
bool    num_parse(const char *s, uint8_t len, num *out);
uint8_t num_format(const num *n, char *buf);   /* buf >= 24 bytes */
bool    num_is_number_obj(obj o);              /* fixnum, T_INT or T_FLOAT */

float num_tof(const num *n);   /* resident (number.c): one copy, not one per bank */

/* *r = a * b; true if that doesn't fit in 32 bits (*r is then left
   alone). In code bank BANK_ARITH (prims/arith.c); other banks call
   num_mul_overflow_far (far.c). */
bool num_mul_overflow(int32_t a, int32_t b, int32_t *r);
bool num_mul_overflow_far(int32_t a, int32_t b, int32_t *r);
bool num_to_int(const num *n, int32_t *out);   /* false if not integral */
int8_t num_cmp(const num *a, const num *b);

float num_sqrt(float x);

#endif
