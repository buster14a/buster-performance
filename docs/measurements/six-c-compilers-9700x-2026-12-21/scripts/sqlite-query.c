// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// SQLite object smoke probe, as in buster-performance compiler-portfolio-2038 v1/sqlite-query.c.
#include <sqlite3.h>
#include <string.h>

int main(void)
{
    sqlite3* db = NULL;
    sqlite3_stmt* result = NULL;
    int status = 1;
    if (strcmp(sqlite3_libversion(), "3.53.2") == 0 && sqlite3_open(":memory:", &db) == SQLITE_OK &&
        sqlite3_exec(db, "CREATE TABLE t(x); INSERT INTO t VALUES (19), (23);", NULL, NULL, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(db, "SELECT sum(x) FROM t", -1, &result, NULL) == SQLITE_OK &&
        sqlite3_step(result) == SQLITE_ROW && sqlite3_column_int(result, 0) == 42 &&
        sqlite3_step(result) == SQLITE_DONE)
    {
        status = 0;
    }
    sqlite3_finalize(result);
    sqlite3_close(db);
    return status;
}
