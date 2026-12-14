// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "sqlite3.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    unsigned char buffer[16384];
    unsigned checksum = 0;
    int verify = argc == 2 && strcmp(argv[1], "verify") == 0;
    if (sqlite3_initialize() != SQLITE_OK)
        return 1;
    sqlite3_test_control(SQLITE_TESTCTRL_PRNG_SEED, 12345, (sqlite3 *)0);
    for (unsigned i = 0; i < 1024; ++i) {
        sqlite3_randomness(sizeof(buffer), buffer);
        checksum += buffer[i];
        if (verify && fwrite(buffer, 1, sizeof(buffer), stdout) != sizeof(buffer))
            return 1;
    }
    if (!verify)
        printf("%u\n", checksum);
    return 0;
}
