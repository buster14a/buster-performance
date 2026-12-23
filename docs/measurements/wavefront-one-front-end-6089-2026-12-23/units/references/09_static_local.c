static inline int dead(void) { _Static_assert(0, "reached"); return 1; }
int live(void) { static int (*p)(void) = dead; return p != 0; }
