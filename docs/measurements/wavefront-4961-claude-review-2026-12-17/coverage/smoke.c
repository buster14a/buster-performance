#include <stdio.h>
#include "sqlite3.h"
static int cb(void* u, int n, char** v, char** c) { (void)u; (void)c; for (int i = 0; i < n; i++) printf("%s ", v[i] ? v[i] : "NULL"); printf("\n"); return 0; }
int main(void)
{
    sqlite3* db;
    char* err = 0;
    if (sqlite3_open(":memory:", &db) != SQLITE_OK) return 1;
    const char* sql =
        "CREATE TABLE t(a INTEGER PRIMARY KEY, b TEXT, c REAL);"
        "WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM n WHERE i < 1000) INSERT INTO t(b, c) SELECT 'x' || i, i * 0.5 FROM n;"
        "CREATE INDEX tb ON t(b);"
        "SELECT count(*), sum(c), max(b) FROM t WHERE a % 7 = 3;"
        "SELECT b FROM t WHERE b LIKE 'x99%' ORDER BY c DESC LIMIT 3;"
        "UPDATE t SET c = c + 1 WHERE a < 10; DELETE FROM t WHERE a > 990;"
        "SELECT group_concat(b, ',') FROM (SELECT b FROM t ORDER BY a LIMIT 5);";
    if (sqlite3_exec(db, sql, cb, 0, &err) != SQLITE_OK) { fprintf(stderr, "%s\n", err); return 1; }
    sqlite3_close(db);
    return 0;
}
