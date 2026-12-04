/* memmap.h — how X16 Logo divides banked RAM. Same layout on the host. */
#ifndef MEMMAP_H
#define MEMMAP_H

/* bank 0: KERNAL */
#define CODE_BANK0     1    /* code banks 1-6 (see bank.h), from LOGO.BNK */
#define CODE_BANKS_MAX 6
#define STACK_BANK0    (CODE_BANK0 + CODE_BANKS_MAX)   /* 7  */
#define STACK_BANKS    4    /* evaluator stack: 16384 entries            */
#define HEAP_BANK0     (STACK_BANK0 + STACK_BANKS)     /* 11 */
#define HEAP_BANKS_MAX 32   /* 32 x 1024 nodes = 32768 handles (15 bits) */
#define HEAP_BANKS_MIN 8
#define MIN_BANKS      (HEAP_BANK0 + HEAP_BANKS_MIN)

#endif
