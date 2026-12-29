/* turtle_config.h — the sprites example's settings for x16-kit/turtle:
   its one hook, the turtle's sprite placed as it moves (flock.h). Part
   of x16-kit (MIT licence; see ../../README.md). */
void flock_place(void);
#define TURTLE_PLACE() flock_place()
