#include <stdio.h>
#include "sqlite3.h"
static int row(void *u, int n, char **v, char **c) { (void)u; (void)c; for (int i = 0; i < n; i++) printf("%s\n", v[i] ? v[i] : "NULL"); return 0; }
int main(void)
{
    sqlite3 *db = NULL;
    int rc = sqlite3_open(":memory:", &db);
    if (rc == SQLITE_OK) rc = sqlite3_exec(db, "CREATE TABLE t(x INTEGER, y TEXT); INSERT INTO t VALUES (1, 'a'), (2, 'b'); SELECT x, y FROM t WHERE x > 1 ORDER BY y;", row, NULL, NULL);
    sqlite3_close(db);
    return rc;
}
