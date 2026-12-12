#include "unit.h"
#include "database.h"

#include <string.h>

int unit_create(const char *name, long long price, const char *description)
{
    if (!name || !*name || price < 0) return 0;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(database_get(),
        "INSERT INTO rooms(name,monthly_price,status,description) "
        "VALUES(?,?, 'EMPTY',?)",
        -1, &stmt, NULL);
    if (rc != SQLITE_OK) return 0;
    sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, price);
    sqlite3_bind_text(stmt, 3, description ? description : "", -1,
                      SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

int unit_update(int id, const char *name, long long price, const char *description)
{
    if (id <= 0 || !name || !*name || price < 0) return 0;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(database_get(),
        "UPDATE rooms SET name=?, monthly_price=?, description=? WHERE id=?",
        -1, &stmt, NULL);
    if (rc != SQLITE_OK) return 0;
    sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, price);
    sqlite3_bind_text(stmt, 3, description ? description : "", -1,
                      SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, id);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE && sqlite3_changes(database_get()) == 1;
}

int unit_delete(int id)
{
    if (id <= 0) return 0;
    sqlite3_exec(database_get(), "BEGIN;", NULL, NULL, NULL);

    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(database_get(),
        "SELECT COUNT(*) FROM leases WHERE room_id=? AND status='ACTIVE'",
        -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, id);
    int occupied = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) occupied = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    if (occupied > 0) {
        sqlite3_exec(database_get(), "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }

    sqlite3_prepare_v2(database_get(), "DELETE FROM rooms WHERE id=?", -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        sqlite3_exec(database_get(), "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }
    sqlite3_exec(database_get(), "COMMIT;", NULL, NULL, NULL);
    return 1;
}
