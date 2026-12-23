static inline int dead(void) { _Static_assert(0, "reached"); return 1; }
int live(void) { __typeof__(dead()) x = 1; return x; }
