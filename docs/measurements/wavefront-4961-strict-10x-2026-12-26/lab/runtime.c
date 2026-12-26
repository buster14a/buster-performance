// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Cross-compiler ABI checks. Link this translation unit, built by GCC or
// Clang, against the *unmodified objects* from the suite (not timed).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "sqlite3.h"
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"

static void check(int ok, const char* message)
{
    if (!ok)
    {
        fprintf(stderr, "failure %s\n", message);
        exit(1);
    }
}

static void scale(sqlite3_context* context, int argc, sqlite3_value** values)
{
    check(argc == 2, "arity");
    ++*(int*)sqlite3_user_data(context);
    sqlite3_result_double(context, sqlite3_value_double(values[0]) * (double)sqlite3_value_int64(values[1]));
}

static void exercise_database(void)
{
    sqlite3* db = NULL;
    sqlite3_stmt* s = NULL;
    int calls = 0;
    check(sqlite3_open(":memory:", &db) == SQLITE_OK, "open");
    check(sqlite3_create_function(db, "scale", 2, SQLITE_UTF8, &calls, scale, NULL, NULL) == SQLITE_OK, "callback");
    check(sqlite3_exec(db, "create table t(v integer primary key, name text);"
                       "create table log(v integer);"
                       "create trigger watch after insert on t begin insert into log values(new.v); end;"
                       "begin;", NULL, NULL, NULL) == SQLITE_OK, "schema");
    check(sqlite3_prepare_v2(db, "insert into t values (?1,?2)", -1, &s, NULL) == SQLITE_OK, "insert");
    for (int i = 1; i <= 2048; ++i)
    {
        char label[32];
        int n = snprintf(label, sizeof(label), "row%d", i);
        check(sqlite3_bind_int64(s, 1, (sqlite3_int64)i) == SQLITE_OK, "int");
        check(sqlite3_bind_text(s, 2, label, n, SQLITE_TRANSIENT) == SQLITE_OK, "text");
        check(sqlite3_step(s) == SQLITE_DONE && sqlite3_reset(s) == SQLITE_OK, "step");
    }
    check(sqlite3_finalize(s) == SQLITE_OK, "close insert");
    check(sqlite3_exec(db, "commit; savepoint a; delete from t where v > 100; rollback to a; release a;",
                       NULL, NULL, NULL) == SQLITE_OK, "transaction");
    const char* sql = "select count(*),sum(scale(.5,t.v)),max(length(name)) from t join log using(v)";
    check(sqlite3_prepare_v2(db, sql, -1, &s, NULL) == SQLITE_OK && sqlite3_step(s) == SQLITE_ROW, "aggregate");
    check(sqlite3_column_int(s, 0) == 2048 && calls == 2048, "rows");
    check(sqlite3_column_double(s, 1) == 1049088. && sqlite3_column_int(s, 2) == 7, "values");
    check(sqlite3_step(s) == SQLITE_DONE && sqlite3_finalize(s) == SQLITE_OK, "finalize");
    check(sqlite3_close(db) == SQLITE_OK, "close");
    printf("SQLite %s, %d callbacks, sum 1049088\n", sqlite3_libversion(), calls);
}

static int cube(lua_State* l)
{
    lua_Integer v = luaL_checkinteger(l, 1);
    lua_pushinteger(l, v * v * v);
    return 1;
}

static void exercise_lua(void)
{
    lua_State* l = luaL_newstate();
    check(l != NULL, "Lua state");
    luaL_openlibs(l);
    lua_pushcfunction(l, cube);
    lua_setglobal(l, "cube");
    const char* program =
        "local g = coroutine.wrap(function() for i = 1,100 do coroutine.yield(cube(i)) end end) "
        "local t, s = {}, 0; for i = 1,100 do t[i] = g(); s = s + t[i] end "
        "table.sort(t,function(x,y) return x>y end); "
        "assert(t[1] == 1000000 and t[100] == 1); "
        "return s, string.format('%.3f', math.sqrt(169.0) / 8)";
    check(luaL_loadstring(l, program) == LUA_OK && lua_pcall(l, 0, 2, 0) == LUA_OK, "Lua program");
    check(lua_tointeger(l, -2) == 25502500 && !strcmp(lua_tostring(l, -1), "1.625"), "Lua result");
    printf("%s, sum %lld, number %s\n", LUA_VERSION, (long long)lua_tointeger(l, -2), lua_tostring(l, -1));
    lua_close(l);
}

static void exercise_math(void)
{
    int checks = 0;
    for (int i = -900; i <= 900; ++i)
    {
        const double x = scalbn(-.875, i);
        int e = 0;
        check(frexp(x, &e) == -.875 && e == i, "musl frexp/scalbn");
        check(hypot(3.0 * i, 4.0 * i) == 5.0 * abs(i), "musl hypot");
        check(round(i + (i < 0 ? -.5 : .5)) == i + (i < 0 ? -1 : 1), "musl round");
        ++checks;
    }
    printf("musl frexp scalbn hypot round, %d inputs each\n", checks);
}

int main(void)
{
    exercise_database();
    exercise_lua();
    exercise_math();
    return 0;
}
