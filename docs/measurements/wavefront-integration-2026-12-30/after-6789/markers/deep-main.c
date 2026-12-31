#include <stdio.h>
#include <string.h>
const char *name(void); int main(void) { puts(name()); return strcmp(name(),"1000") != 0; }
