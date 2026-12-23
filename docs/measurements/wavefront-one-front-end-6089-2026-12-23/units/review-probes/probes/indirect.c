static inline int dead(void) { _Static_assert(0,"dead"); return 0; }
static inline int wrap(void) { return dead(); }
int live(void) { return wrap(); }
