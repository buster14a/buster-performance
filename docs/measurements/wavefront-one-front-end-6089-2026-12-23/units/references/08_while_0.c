static inline int dead(void) { _Static_assert(0, "reached"); return 1; }
int live(void) { while (0) dead(); return 1; }
