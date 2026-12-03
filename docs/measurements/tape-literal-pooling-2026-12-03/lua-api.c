#include "lauxlib.h"
#include "lua.h"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
int main(void)
{
    lua_State *state=luaL_newstate();
    if (!state) { return 2; }
    uint64_t sum=0;
    for (unsigned r=0;r<512;++r) {
        lua_createtable(state,256,0);
        for (unsigned i=1;i<=256;++i) {
            lua_pushinteger(state,(lua_Integer)(r*257u+i));
            lua_pushinteger(state,(lua_Integer)i);
            lua_rotate(state,-2,1);
            lua_settable(state,-3);
        }
        for (unsigned i=1;i<=256;++i) {
            int numeric=0;
            if (lua_geti(state,-1,(lua_Integer)i)!=LUA_TNUMBER) { return 3; }
            lua_Integer n=lua_tointegerx(state,-1,&numeric);
            if (!numeric || n!=(lua_Integer)(r*257u+i)) { return 4; }
            sum+=(uint64_t)n;
            lua_pop(state,1);
        }
        lua_pop(state,1);
    }
    lua_close(state);
    printf("131072 Lua API round trips, sum=%" PRIu64 "\n",sum);
    return 0;
}
