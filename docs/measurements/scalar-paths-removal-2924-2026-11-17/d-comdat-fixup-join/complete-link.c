#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

static void finish(void)
{
    puts("complete");
}

static void* work(void* argument)
{
    int* value = argument;
    *value = *value * 3 + 1;
    return argument;
}

int main(void)
{
    pthread_t thread;
    int value = 14;
    if (atexit(finish) != 0 || pthread_create(&thread, 0, work, &value) != 0 || pthread_join(thread, 0) != 0)
    {
        return 2;
    }
    printf("%d\n", value);
    return value != 43;
}
