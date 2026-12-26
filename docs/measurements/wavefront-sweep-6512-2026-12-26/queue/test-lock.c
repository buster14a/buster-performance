#define _GNU_SOURCE
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <signal.h>
#include <assert.h>

int main(int argc, char **argv)
{
    assert(argc==5 && !strcmp(argv[2],"--sweep") && !strcmp(argv[3],"hold"));
    assert(chdir(argv[4])==0);
    const char* owner=getenv("EXCLUSIVE_OWNER");
    assert(owner && !strcmp(strrchr(argv[4],'/')+1,owner));
    FILE *log=fopen("../acquired","a");
    assert(log && fprintf(log,"%s\n",owner)>0 && fclose(log)==0);
    for (int i=0;i<800 && access("release",F_OK)!=0;i++)
        usleep(25000);
    assert(access("release",F_OK)==0);
    return rename("last.raw","raw/p3696-shell.raw")!=0;
}
