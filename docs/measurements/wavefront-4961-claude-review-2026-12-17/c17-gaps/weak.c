#pragma weak hook
int hook(void);
int call_hook(void) { return hook ? hook() : -1; }
