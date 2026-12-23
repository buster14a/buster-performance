static inline int dead(void) { _Static_assert(0, "reached"); return 1; }
int live(void) { return 1; return dead(); }
