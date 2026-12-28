#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
static const int raw[]={32,109,46,47,114,116,120,121,58,61,24,0,1,2,16,17,18,19,20,21,22,23,25,26,28};
static const int grp[]={1023, (1<<7)|(1<<10)|(1<<5),1<<6,1<<7,1<<4,1<<4,1<<3,1<<1,0};
static const char name[]="=>+-<:&|*";
static int codes[9],M=128,N=25;
static uint64_t tries;
typedef __uint128_t U;
static U row[9][128];
static U any[128];
static bool search(int i,U used,U hit){
    ++tries;
    if(i==9)return true;
    for(int k=0;k<M;k++)if(!(row[i][k]&used)&&!(any[k]&hit)){
        codes[i]=k;
        if(search(i+1,used|any[k],hit|row[i][k]))return true;
        if(!i)break;
    }
    return false;
}
int main(int argc,char **argv){
    if(argc>1)N=atoi(argv[1]);
    if(argc>2)M=atoi(argv[2]);
    for(int k=0;k<M;k++)for(int j=0;j<N;j++){
        U m=(U)1<<((k+raw[j])%M);any[k]|=m;
        for(int i=0;i<9;i++)if(grp[i]&(1<<j))row[i][k]|=m;
    }
    if(search(0,0,0))for(int i=0;i<9;i++)printf("%c %d\n",name[i],codes[i]);
    printf("%lu tries\n",tries);
    return 0;
}
