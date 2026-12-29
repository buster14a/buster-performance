// Run the fixture suites whose driver argument is one executable with the optimizer at -O2.
// Compile next to no other inputs. BUSTER_OPT is the absolute path of the driver under test.
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    char* driver = getenv("BUSTER_OPT");
    char** args = calloc((size_t)argc + 2u, sizeof(*args));
    if (driver != NULL && args != NULL)
    {
        args[0] = driver;
        args[1] = "-O2";
        for (int i = 1; i < argc; ++i)
        {
            args[i + 1] = argv[i];
        }
        execv(driver, args);
        perror("execv buster-opt");
    }
    free(args);
    return 125;
}
