// Stand-in exclusive.sh. Run one of 12 holds at a time, with an independent CI client.
#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <time.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <fcntl.h>
static long long micros(void)
{
    struct timespec t;
    assert(!clock_gettime(CLOCK_MONOTONIC, &t));
    return t.tv_sec * 1000000LL + t.tv_nsec / 1000;
}
int main(int argc, char **argv)
{
    int ci=argc==2 && !strcmp(argv[1],"ci");
    assert(ci || (argc==5 && !strcmp(argv[2],"--sweep") && !strcmp(argv[3],"hold") && !chdir(argv[4])));
    const char *name=ci?"ci":getenv("EXCLUSIVE_OWNER");
    assert(name && (ci||!strcmp(strrchr(argv[4],'/')+1,name)));
    int lock=open("../machine",O_CREAT|O_RDWR,0600);
    assert(lock>=0);
    for (int i=0;!ci||access("../stop",F_OK)!=0;i++)
    {
        if (ci) usleep(30000);
        const long long queued=micros();
        assert(flock(lock,LOCK_EX)==0);
        const long long entered=micros();
        int number=0;
        if(!ci)
        {
            assert(i==0);
            char next[64],target[64];
            FILE *staged=fopen("steps","r");
            assert(staged);
            while(fscanf(staged,"%63s",next)==1)
            {
                number++;
                snprintf(target,sizeof target,"raw/%.54s",next);
                if (access(target,F_OK)!=0)
                {
                    assert(!rename(next,target));
                    break;
                }
            }
            assert(!feof(staged) && number<=12);
            fclose(staged);
        }
        usleep(ci?3000:20000);
        FILE *log=fopen("../acquired","a");
        assert(log && fprintf(log,"%s %d %lld %lld %lld\n",name,number,queued,entered,micros())>0 && !fclose(log));
        assert(!flock(lock,LOCK_UN));
        if(!ci)break;
    }
    return 0;
}
