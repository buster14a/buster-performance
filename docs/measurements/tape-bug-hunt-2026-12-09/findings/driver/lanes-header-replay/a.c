/* a.c: the longer file, so the lane compiles it first. VERSION_MAJOR, VERSION_MINOR and FEATURE
   are not macros in this unit. */
#include "h.h"
int a_first(void) { return version[0] + feature_enabled; }
