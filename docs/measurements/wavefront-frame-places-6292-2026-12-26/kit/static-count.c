// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// objdump -dw --no-show-raw-insn OBJ | ./static-count ARM UNIT
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv)
{
    char line[2048];
    char indirect[32] = "";
    int rows = 0;
    int frame = 0;
    int pair = 0;
    int use = 0;
    int lea = 0;
    int access = 0;
    while (fgets(line, sizeof(line), stdin))
    {
        char* instruction = strstr(line, ":\t");
        if (instruction != NULL)
        {
            instruction += 2;
            rows += 1;
            const int address = !strncmp(instruction, "lea ", 4);
            const int move = !strncmp(instruction, "mov", 3) || !strncmp(instruction, "vmov", 4);
            const char* local = strstr(instruction, "(%rbp)");
            if (indirect[0] != 0 && strstr(instruction, indirect))
            {
                pair += address;
                use += move;
            }
            indirect[0] = 0;
            lea += address;
            access += move && local != NULL;
            if (address && local && local[6] == ',')
            {
                char reg[16];
                if (sscanf(local + 7, "%15s", reg) == 1)
                {
                    snprintf(indirect, sizeof(indirect), "(%s)", reg);
                    frame += 1;
                }
            }
        }
        else
        {
            indirect[0] = 0;
        }
    }
    const int ok = argc == 3 && !ferror(stdin) && rows > 0;
    if (ok)
    {
        printf("%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\n", argv[1], argv[2], rows, lea, frame, pair, use, access);
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
