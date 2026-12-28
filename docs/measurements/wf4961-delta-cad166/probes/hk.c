#include <stdint.h>
#include <stdio.h>
#include "probek/src/buster/compiler/delta_probe.h"
int main(void){
if(fread(&dt, sizeof(dt),1,stdin)!=1)return 1;
for(int j=40;j<=70;j++)if(dt.stats[j])printf("%d %lu | ",j,dt.stats[j]);puts("");return 0;
}
