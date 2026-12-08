/* memmap.h — how X16 Logo divides banked RAM. Same layout on the host. */
#ifndef MEMMAP_H
#define MEMMAP_H

/* bank 0: KERNAL */
#define CODE_BANK0     1    /* code banks 1-8 (see bank.h), from LOGO.BNK;
                               8 is reserved so later code banks don't
                               move the stack and heap again            */
#define CODE_BANKS_MAX 8
#define STACK_BANK0    (CODE_BANK0 + CODE_BANKS_MAX)   /* 9  */
#define STACK_BANKS    8    /* evaluator stack: up to 32512 entries      */
#define HEAP_BANK0     (STACK_BANK0 + STACK_BANKS)     /* 17 */
#define HEAP_BANKS_MAX 32   /* 32 x 1024 nodes = 32768 handles (15 bits) */
#define HEAP_BANKS_MIN 8
#define MIN_BANKS      (HEAP_BANK0 + HEAP_BANKS_MIN)   /* 25 = 200 KB */

#endif
