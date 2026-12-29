/* turtle_config.h — X16 Forth's settings for x16-kit/turtle (its
   turtle_place.h says what each means): the engine in bank 11 with the
   turtle words (sys11.c), its lines past the edges in bank 7 (where
   there was room), reached through main.c's b7_turtle_edge_line; one turtle, sprite 1, placed
   as it moves (sys11.c forth_turtle_place); the kit's own arithmetic.
   The images are bank 12 (forth.h IMAGES_BANK). */
#if defined(__mos__)
#define TURTLE_BANK 11
#define TURTLE_LINES_BANK 7
#define TURTLE_LINE b7_turtle_edge_line
#include <stdint.h>
void b7_turtle_edge_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c, uint8_t how);
#endif
void forth_turtle_place(void);
#define TURTLE_PLACE() forth_turtle_place()
#define TURTLE_HIDE() spr_set(1, 0, 0, 0, false)
