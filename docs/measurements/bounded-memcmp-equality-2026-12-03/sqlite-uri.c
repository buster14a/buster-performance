#include "sqlite3.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    uint64_t digest=0;
    for (unsigned i=0;i<384;i++) {
        char uri[160];
        snprintf(uri,sizeof uri,"file:token%u?mode=memory&cache=private&mark=hi%%20%u&vfs=unix",i%17,i);
        sqlite3 *db=0; sqlite3_stmt *q=0;
        if (sqlite3_open_v2(uri,&db,SQLITE_OPEN_READWRITE|SQLITE_OPEN_CREATE|SQLITE_OPEN_URI,0)!=SQLITE_OK) return 1;
        if (sqlite3_prepare_v2(db,"SELECT CAST(?1 AS NUMERIC)*17 + 3, typeof(CAST(?2 AS NUMERIC))",-1,&q,0)!=SQLITE_OK) return 2;
        char value[32]; snprintf(value,sizeof value,"%u",i*37u+11u);
        if (sqlite3_bind_text(q,1,value,-1,SQLITE_TRANSIENT)!=SQLITE_OK || sqlite3_bind_text(q,2,value,-1,SQLITE_TRANSIENT)!=SQLITE_OK || sqlite3_step(q)!=SQLITE_ROW) return 3;
        int n=sqlite3_column_int(q,0);
        if (n!=(int)((i*37u+11u)*17u+3u) || strcmp((const char *)sqlite3_column_text(q,1),"integer")!=0) return 4;
        digest=digest*UINT64_C(1099511628211)+(unsigned)n;
        if (sqlite3_step(q)!=SQLITE_DONE || sqlite3_finalize(q)!=SQLITE_OK || sqlite3_close(db)!=SQLITE_OK) return 5;
    }
    printf("%016" PRIx64 "\n",digest);
    return 0;
}
