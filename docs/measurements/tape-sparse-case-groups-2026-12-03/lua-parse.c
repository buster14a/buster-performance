#include "lua.h"
#include "lauxlib.h"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { lines=768, repetitions=32 };
static char source[lines*96];
int main(void)
{
    char *p=source;
    memcpy(p,"local sum = 0\n",14); p+=14;
    long expected=0;
    for (unsigned i=0;i<lines;++i) {
        unsigned a=i*7u%10000u+1234u,b=i*13u%1000u+50u;
        int written=snprintf(p,sizeof(source)-(size_t)(p-source),"sum = (sum + %u - %u)\t -- token %u\n",a,b,i);
        if (written<0 || (size_t)written>=sizeof(source)-(size_t)(p-source)) return 2;
        p+=written;expected+=(long)a-(long)b;
    }
    memcpy(p,"return sum",10);p+=10;
    lua_State *state=luaL_newstate();
    if (state==NULL) return 3;
    uint64_t digest=0;
    for (unsigned r=0;r<repetitions;++r) {
        if (luaL_loadbufferx(state,source,(size_t)(p-source),"bitmap-input","t")!=LUA_OK ||
            lua_pcall(state,0,1,0)!=LUA_OK || !lua_isinteger(state,-1) || lua_tointeger(state,-1)!=expected) return 4;
        digest=digest*UINT64_C(1099511628211)+(uint64_t)lua_tointeger(state,-1);
        lua_pop(state,1);
    }
    lua_close(state);
    printf("%016" PRIx64 "\n",digest);
    return 0;
}
