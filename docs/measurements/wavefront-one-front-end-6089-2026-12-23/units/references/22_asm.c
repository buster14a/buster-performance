static inline int dead(void) { _Static_assert(0, "reached"); return 1; }
void live(void) { __asm__("" : : "r"(dead())); }
