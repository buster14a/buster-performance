#include <fcntl.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    const char* out = NULL;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
        {
            out = argv[++i];
        }
        else if (strncmp(argv[i], "-o", 2) == 0 && argv[i][2] != '\0')
        {
            out = argv[i] + 2;
        }
    }
    if (out != NULL)
    {
        int fd = open(out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) close(fd);
    }
    return 0;
}
