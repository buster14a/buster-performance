static inline int dead(void){ _Static_assert(0, "dead"); return 0; }
int live(void) { static int (*p)(void) = dead; return 0; }
