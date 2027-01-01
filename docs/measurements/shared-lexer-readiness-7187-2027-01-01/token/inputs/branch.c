#if PROBE_LEVEL == 0
int direct_setting = PROBE_LEVEL;
#elif PROBE_LEVEL == 2
int opt_setting = PROBE_LEVEL;
#else
#error bad option
#endif
