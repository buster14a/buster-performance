#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>
int run(int argc)
{
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%d", argc);
    return (int)strlen(buffer) + (int)sqrt((double)argc) + abs(argc) + isdigit(buffer[0]) + (errno != 0) + (int)(time(NULL) & 1);
}
