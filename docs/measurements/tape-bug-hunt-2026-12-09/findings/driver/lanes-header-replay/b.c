#define VERSION_MAJOR 3
#define VERSION_MINOR 14
#define FEATURE 1
#include "h.h"
int printf(const char *, ...);
int main(void) { printf("%s feature=%d\n", version, feature_enabled); return 0; }
