/* the Linux kernel's IS_ENABLED shape */
#define ARG_PLACEHOLDER_1 0,
#define SECOND(ignored, val, ...) val
#define IS_DEF2(arg1_or_junk) SECOND(arg1_or_junk 1, 0)
#define IS_DEF1(val) IS_DEF2(ARG_PLACEHOLDER_##val)
#define IS_ENABLED(option) IS_DEF1(option)
static inline const char *cfg(void) { return IS_ENABLED(CFG) ? "yes" : "no"; }
