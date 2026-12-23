static inline int dead(void) { _Static_assert(0, "reached"); return 1; }
static inline int two(void) { return dead(); }
int live(void) { return two(); }
