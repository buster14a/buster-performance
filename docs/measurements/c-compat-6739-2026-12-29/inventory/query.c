// Input: one C identifier per line. Only the front end supplies the answers.
// Keep the two sentinel bytes so that even an all-zero run needs .data.
#include <ctype.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[256];
    int status = 0;
    puts("unsigned char buster_queries[] = {\n    97,");
    while (fgets(line, sizeof(line), stdin))
    {
        const size_t n = strcspn(line, "\n");
        if (n == 0 || line[n] != '\n' || isdigit((unsigned char)line[0]))
        {
            status = 1;
            break;
        }
        line[n] = 0;
        for (size_t i = 0; i < n; ++i)
        {
            if (!isalnum((unsigned char)line[i]) && line[i] != '_')
            {
                status = 1;
                break;
            }
        }
        if (status)
        {
            break;
        }
        printf("#if __has_builtin(%s)\n    1,\n#else\n    0,\n#endif\n", line);
    }
    puts("    98\n};");
    return status || ferror(stdin) || fflush(stdout) || ferror(stdout);
}
