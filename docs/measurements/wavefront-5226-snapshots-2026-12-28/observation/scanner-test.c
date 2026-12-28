// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Guard both input tails. Compare the direct packed name stream with a
// scalar copy on a deterministic mixture of empty, dense and sparse spans.
#define _GNU_SOURCE
#include "scanner.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>

enum { NAMES = 2049, MAX_LEN = 257, WORDS = (NAMES+31)/32 };
static uint8_t* end_k;
static uint8_t* end_p;
static uint8_t* end_map;
static uint32_t seed = 164129, kinds_seen[256];
static uint32_t total, ids, matches, counters[4];

static uint32_t draw(void)
{
    seed = seed*1664525u+1013904223u;
    return seed>>8;
}

static uint8_t* boundary(size_t n)
{
    uint8_t* p = mmap(NULL,2*n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(p != MAP_FAILED && !mprotect(p+n,n,PROT_NONE));
    return p+n;
}

static void trial(unsigned n, unsigned mode, bool packed)
{
    uint32_t expect[MAX_LEN], oracle[MAX_LEN], data[MAX_LEN], got[MAX_LEN], model[WORDS];
    uint32_t* open = (uint32_t*)end_map-WORDS;
    uint8_t* k = end_k-n;
    for (unsigned j = 0; j < WORDS; ++j) open[j] = model[j] = draw()|(draw()<<24);
    unsigned count = 0, names = 0, written = 0;
    for (unsigned i = 0; i < n; ++i)
    {
        unsigned kind = 0;
        switch (mode)
        {
        case 0: kind = 16; break;                  // no payload at all
        case 1: kind = 1; break;                   // every lane names an identifier
        case 2: kind = i%256; break;               // include the 15/16 and 141/142 transitions
        case 3: kind = i+1 == n ? 1 : 16; break;   // last dword and last byte at the guard
        case 4: kind = i&1 ? 1 : 255; break;
        case 5: kind = i%64 == 63 ? 1 : 141; break;
        default: kind = draw()%5 ? draw()%256 : 1; break;
        }
        ++kinds_seen[kind];
        k[i]=(uint8_t)kind;
        uint32_t value = UINT32_MAX;
        if (kind == 1)
        {
            value = mode == 1 ? i%4 : (mode == 3 ? NAMES-1 : draw()%NAMES);
            oracle[names++] = value;
            uint32_t flag=UINT32_C(1)<<(value%32);
            if (model[value/32]&flag)
            {
                model[value/32]&=~flag;
                expect[count++]=value;
            }
        }
        if (!packed || kind < 16 || kind >= 142) data[written++]=value;
    }
    uint32_t* p=(uint32_t*)end_p-written;
    if (written) memcpy(p,data,written*sizeof(*p));
    NameScan scan = {.max_id=NAMES-1,.capacity=MAX_LEN,.remaining=open,.order=got,.oracle=oracle,.expected=names};
    stream_slice(&scan,k,p,n,written,packed);
    assert(scan.dwords==written && scan.names==names && scan.checked==names);
    assert(scan.found==count && scan.matches==count+scan.duplicates);
    assert(!memcmp(expect,got,count*sizeof(*got)) && !memcmp(open,model,sizeof(model)));
    total++;
    ids+=names;
    matches+=count;
    counters[packed*2+(n%64!=0)]++;
}

int main(void)
{
    long page=sysconf(_SC_PAGESIZE);
    assert(page>=4096);
    end_k=boundary((size_t)page);
    end_p=boundary((size_t)page);
    end_map=boundary((size_t)page);
    for (unsigned n=0; n<=MAX_LEN; ++n)
        for (unsigned mode=0; mode<64; ++mode)
            for (unsigned variant=0; variant<2; ++variant)
                trial(n,mode,variant!=0);
    for (unsigned k=0; k<=255; k++) assert(kinds_seen[k]);
    assert(!munmap(end_k-page,2*(size_t)page));
    assert(!munmap(end_p-page,2*(size_t)page));
    assert(!munmap(end_map-page,2*(size_t)page));
    printf("cases=%u raw=%u raw_tails=%u packed=%u packed_tails=%u identifiers=%u new=%u kinds=256\n",
           total,counters[0],counters[1],counters[2],counters[3],ids,matches);
}
