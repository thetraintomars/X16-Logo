/* turtle_config.h — X16 Forth's settings for x16-kit/turtle (its
   turtle_place.h says what each means): the engine in bank 11 with the
   turtle words (sys11.c), its lines past the edges in bank 7 (where
   there was room), reached through main.c's b7_turtle_edge_line; turtles
   1-32 (TELL), turtle n as sprite n, placed as it moves (sys11.c
   forth_turtle_place), the others' states in bank 17; FILLED's points
   (TURTLE_ON_POINT); the kit's own arithmetic.
   The images are bank 12 (forth.h IMAGES_BANK). */
#if defined(__mos__)
#define TURTLE_BANK 11
#define TURTLE_LINES_BANK 7
#define TURTLE_LINE b7_turtle_edge_line
#define TURTLE_MANY_BANK 17 /* several turtles' states (forth.h FILES_BANK: room) */
#include <stdint.h>
void b7_turtle_edge_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c, uint8_t how);
#endif
void forth_turtle_place(void);
#define TURTLE_PLACE() forth_turtle_place()
#define TURTLE_HIDE() spr_set(turtle_num, 0, 0, 0, false)
/* FILLED (sys11.c): each place a move ends at, while it runs */
extern uint8_t forth_poly_on;
void forth_poly_note(int16_t x, int16_t y);
#define TURTLE_ON_POINT(x, y)                                                                      \
    do {                                                                                           \
        if (forth_poly_on)                                                                         \
            forth_poly_note(x, y);                                                                 \
    } while (0)
/* a turtle moving by itself (tmotion.c, bank 16): its slot of the sprite
   motion and the turtle kept in step; nothing for a turtle that isn't */
extern uint32_t forth_moving;
extern uint8_t forth_tm_cur; /* the current turtle: 1 moving, 2 by SETSPEED */
void b16_tm(uint8_t op);
enum { TM_PULL_, TM_PUSH_, TM_NOTE_, TM_TURNED_, TM_EDGE_, TM_STOPALL_ }; /* fsys.h TM_* */
#define TURTLE_PULL()                                                                              \
    do {                                                                                           \
        if (forth_tm_cur & 1)                                                                \
            b16_tm(TM_PULL_);                                                                      \
    } while (0)
#define TURTLE_PUSH()                                                                              \
    do {                                                                                           \
        if (forth_tm_cur & 1)                                                                \
            b16_tm(TM_PUSH_);                                                                      \
    } while (0)
#define TURTLE_NOTE()                                                                              \
    do {                                                                                           \
        if (forth_tm_cur & 1)                                                                \
            b16_tm(TM_NOTE_);                                                                      \
    } while (0)
#define TURTLE_TURNED()                                                                            \
    do {                                                                                           \
        if (forth_tm_cur & 2)                                                                \
            b16_tm(TM_TURNED_);                                                                    \
    } while (0)
#define TURTLE_ON_EDGE() b16_tm(TM_EDGE_) /* one edge mode for moving turtles and sprites */
#define TURTLE_ON_HOME_ALL()                                                                       \
    do {                                                                                           \
        if (forth_moving)                                                                          \
            b16_tm(TM_STOPALL_);                                                                   \
    } while (0)
