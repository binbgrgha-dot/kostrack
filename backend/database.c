#include "database.h"

#include <stdio.h>
#include <stdlib.h>

static sqlite3 *db = NULL;

sqlite3 *database_open(const char *path)
{
    if (sqlite3_open(path, &db) != SQLITE_OK) {
        fprintf(stderr, "Database open failed: %s\n",
                db ? sqlite3_errmsg(db) : "unknown error");
        if (db) {
            sqlite3_close(db);
            db = NULL;
        }
    }
    if (db) {
        sqlite3_busy_timeout(db, 5000);
        sqlite3_exec(db, "PRAGMA foreign_keys = ON;", NULL, NULL, NULL);
        sqlite3_exec(db, "PRAGMA journal_mode = WAL;", NULL, NULL, NULL);
    }
    return db;
}

void database_close(void)
{
    if (db) {
        sqlite3_close(db);
        db = NULL;
    }
}

sqlite3 *database_get(void)
{
    return db;
}

int database_init(const char *path)
{
    if (!database_open(path)) {
        return 0;
    }

    FILE *file = fopen("database/schema.sql", "rb");
    if (!file) {
        fprintf(stderr, "Cannot open database/schema.sql\n");
        return 0;
    }
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    rewind(file);
    char *sql = (char *)malloc((size_t)length + 1);
    if (!sql) {
        fclose(file);
        return 0;
    }
    size_t read = fread(sql, 1, (size_t)length, file);
    fclose(file);
    sql[read] = '\0';

    char *error = NULL;
    int result = sqlite3_exec(db, sql, NULL, NULL, &error);
    free(sql);
    if (result != SQLITE_OK) {
        fprintf(stderr, "Schema failed: %s\n", error ? error : "unknown error");
        sqlite3_free(error);
        return 0;
    }
    return 1;
}

int database_seed_if_empty(void)
{
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT COUNT(*) FROM rooms;", -1, &stmt, NULL) != SQLITE_OK) {
        return 0;
    }
    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    if (count > 0) {
        return 1;
    }

    const char *seed =
        "BEGIN;\n"
        "INSERT INTO rooms(name,monthly_price,status,description) VALUES\n"
        "('A-101',800000,'EMPTY','Kamar lantai satu'),\n"
        "('A-102',850000,'EMPTY','Kamar lantai satu'),\n"
        "('B-201',1200000,'EMPTY','Kamar lantai dua');\n"
        "COMMIT;";
    char *error = NULL;
    if (sqlite3_exec(db, seed, NULL, NULL, &error) != SQLITE_OK) {
        fprintf(stderr, "Seed failed: %s\n", error ? error : "unknown error");
        sqlite3_free(error);
        return 0;
    }
    return 1;
}
