#include "sqlite3.h"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { variants=16, elements=48, repetitions=512, max_text=8192 };
static char inputs[variants][max_text];

int main(void)
{
    for (unsigned v=0; v<variants; ++v) {
        char *out=inputs[v]; *out++='[';
        for (unsigned i=0; i<elements; ++i) {
            int written=snprintf(out,max_text-(size_t)(out-inputs[v]),
                "%s { \"x\" : %d, \"ok\": %s, \"label\": \"v%u\\t%u\", \"parts\" : [null, -12.5e2, %u] }",
                i?",":"",(int)(v*73+i*7)-600,i%2?"true":"false",v,i,v+i);
            if (written<0 || (size_t)written>=max_text-(size_t)(out-inputs[v])) return 2;
            out+=written;
        }
        *out++=']'; *out=0;
    }
    sqlite3 *db=NULL; sqlite3_stmt *stmt=NULL;
    if (sqlite3_open(":memory:",&db)!=SQLITE_OK || sqlite3_prepare_v2(db,
        "SELECT json_array_length(?1),json_extract(?1,'$[17].x'),json_type(?1,'$[3].ok'),json_extract(?1,'$[2].parts[1]')",
        -1,&stmt,NULL)!=SQLITE_OK) return 3;
    uint64_t digest=0;
    for (unsigned r=0;r<repetitions;++r) {
        unsigned v=(r*7u)%variants;
        if (sqlite3_bind_text(stmt,1,inputs[v],-1,SQLITE_STATIC)!=SQLITE_OK || sqlite3_step(stmt)!=SQLITE_ROW ||
            sqlite3_column_int(stmt,0)!=elements || sqlite3_column_int(stmt,1)!=(int)(v*73+17*7)-600 ||
            strcmp((const char *)sqlite3_column_text(stmt,2),"true")!=0 || sqlite3_column_double(stmt,3)!=-1250.0) return 4;
        digest=digest*UINT64_C(1099511628211)+(uint32_t)sqlite3_column_int(stmt,1);
        if (sqlite3_step(stmt)!=SQLITE_DONE || sqlite3_reset(stmt)!=SQLITE_OK || sqlite3_clear_bindings(stmt)!=SQLITE_OK) return 5;
    }
    int ok=sqlite3_finalize(stmt)==SQLITE_OK && sqlite3_close(db)==SQLITE_OK;
    printf("%016" PRIx64 "\n",digest);
    return !ok;
}
