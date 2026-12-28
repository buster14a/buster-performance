#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <immintrin.h>
#define BUSTER_WF_DEF_BATCH_MAX 8u
#define BUSTER_WF_DEF_KIND_INT 1u
#define BUSTER_WF_DEF_KIND_LAZY 2u
#include "panel.inc"

static unsigned rng=974661;
static unsigned r(unsigned n){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng%n;}
static bool letter(unsigned c){return c=='_'||c=='$'||(c|32u)-'a'<26;}
static bool digit(unsigned c){return c-'0'<10;}
static bool blank(unsigned c){return c==' '||c=='\t';}
static uint64_t hash(const uint8_t* s,unsigned n) {
    uint8_t a[32]={0}; memcpy(a,s,n);
    uint64_t b;memcpy(&b,a,8);
    return n<=8 ? wf_t1s_hash8(b) : wf_t1_hash24_ymm(_mm256_loadu_si256((const __m256i*)a));
}
static uint32_t cols[9],wrote[9];
static void compare(const uint8_t* s,unsigned base,unsigned i) {
    uint64_t h[8]={0},next=base;
    uint32_t off[8]={0},val[8]={0},meta[8]={0};
    unsigned k=wf_def_columns(s,base,h,off,val,meta,&next);
    if(k>8)abort();
    cols[k]++;
    unsigned end=base;
    for(unsigned j=0;j<k;j++){
        unsigned q=end+8;
        unsigned n=0,v=0,kind=0,p,sz=0;
        bool ok=!memcmp(s+end,"#define",7)&&blank(s[end+7])&&letter(s[q]);
        while(letter(s[q+n])||digit(s[q+n]))n++;
        p=q+n;
        ok=ok&&n<=24;
        if(blank(s[p])){
            p++;
            if(letter(s[p]) || (s[p]=='0'&&(letter(s[p+1])||digit(s[p+1])))){
                v=q+n;
                while(letter(s[p+sz])||digit(s[p+sz]))sz++;
                ok=ok&&sz<=7;
                kind=2+((sz+2)<<8);
                p+=sz;
            }else if(digit(s[p])){
                kind=1;
                while(digit(s[p+sz])){v=10*v+s[p+sz]-'0';sz++;}
                ok=ok&&sz<=7&&(sz==1||s[p]!='0');
                p+=sz;
            }
        }
        ok=ok&&s[p]=='\n'&&p<base+256;
        if(!ok||off[j]!=q||val[j]!=v||meta[j]!=(kind*256+n)||hash(s+q,n)!=h[j]){
            fprintf(stderr,"mismatch case=%u k=%u j=%u ok=%d off=%u/%u meta=%x/%x v=%u/%u\n",i,k,j,ok,off[j],q,meta[j],kind*256+n,val[j],v);
            FILE* f=fopen("panel.bad","wb");fwrite(s+base,1,512,f);fclose(f);exit(1);
        }
        wrote[sz]++;
        end=p+1;
    }
    if(end!=next)abort();
}
int main(int argc,char**argv){
 uint8_t s[1024]={0};
 for(unsigned i=0;i<strtoul(argv[1],0,0);i++){
   unsigned b=r(64),k=b;
   for(unsigned j=0;j<10;j++){
     memcpy(s+k,"#define",7);k+=7;s[k++]=r(2)?' ':'\t';s[k++]="x$_"[r(3)];
     for(unsigned n=r(i%4==0?32:24);n;n--)s[k++]="X012x$A_bvr453Gz"[r(16)];
     unsigned l=r(9);
     if(l<8){s[k++]=r(2)?' ':'\t';if(l>0)s[k++]="0123456789_XAb$"[r(15)];for(unsigned n=1;n<l;n++)s[k++]='0'+r(10);}
     s[k++]='\n';
   }
   for(unsigned n=r(5);n;n--)s[b+r(256)]=(uint8_t)(r(8)==0?'\n':r(256));
   compare(s,b,i);
 }
 for(unsigned i=0;i<=8;i++)printf("%u lanes %u digits %u\n",i,cols[i],wrote[i]);
}
