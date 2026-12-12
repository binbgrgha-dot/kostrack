#include "tenant.h"
#include "database.h"
#include "date_utils.h"

#include <stdio.h>
#include <string.h>

int tenant_create(const char *name, const char *phone, int room_id,
                  const char *start_date, int duration_months, long long rent_price)
{
    if (!name || !*name || !phone || !*phone || room_id <= 0 ||
        !start_date || rent_price < 0 ||
        (duration_months != 1 && duration_months != 3 &&
         duration_months != 6 && duration_months != 12)) {
        return 0;
    }
    Date anchor;
    if (!date_parse(start_date, &anchor)) return 0;

    sqlite3 *db = database_get();
    sqlite3_exec(db, "BEGIN;", NULL, NULL, NULL);

    sqlite3_stmt *check = NULL;
    sqlite3_prepare_v2(db,
        "SELECT status FROM rooms WHERE id=?", -1, &check, NULL);
    sqlite3_bind_int(check, 1, room_id);
    int available = 0;
    if (sqlite3_step(check) == SQLITE_ROW &&
        strcmp((const char *)sqlite3_column_text(check, 0), "EMPTY") == 0) {
        available = 1;
    }
    sqlite3_finalize(check);
    if (!available) {
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }

    sqlite3_stmt *tenant = NULL;
    sqlite3_prepare_v2(db,
        "INSERT INTO tenants(full_name,phone,status) VALUES(?,?,'ACTIVE')",
        -1, &tenant, NULL);
    sqlite3_bind_text(tenant, 1, name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(tenant, 2, phone, -1, SQLITE_TRANSIENT);
    if (sqlite3_step(tenant) != SQLITE_DONE) {
        sqlite3_finalize(tenant);
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }
    sqlite3_finalize(tenant);
    int tenant_id = (int)sqlite3_last_insert_rowid(db);

    sqlite3_stmt *lease = NULL;
    sqlite3_prepare_v2(db,
        "INSERT INTO leases(tenant_id,room_id,start_date,duration_months,"
        "rent_price,status) VALUES(?,?,?,?,?,'ACTIVE')",
        -1, &lease, NULL);
    sqlite3_bind_int(lease, 1, tenant_id);
    sqlite3_bind_int(lease, 2, room_id);
    sqlite3_bind_text(lease, 3, start_date, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(lease, 4, duration_months);
    sqlite3_bind_int64(lease, 5, rent_price);
    if (sqlite3_step(lease) != SQLITE_DONE) {
        sqlite3_finalize(lease);
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }
    sqlite3_finalize(lease);
    int lease_id = (int)sqlite3_last_insert_rowid(db);

    Date period_end;
    date_add_months(&anchor, duration_months, &period_end);
    char period_end_text[11];
    date_format(&period_end, period_end_text, sizeof(period_end_text));

    sqlite3_stmt *invoice = NULL;
    sqlite3_prepare_v2(db,
        "INSERT INTO invoices(lease_id,period_start,period_end,due_date,"
        "amount,status) VALUES(?,?,?,?,?,?)",
        -1, &invoice, NULL);
    sqlite3_bind_int(invoice, 1, lease_id);
    sqlite3_bind_text(invoice, 2, start_date, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(invoice, 3, period_end_text, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(invoice, 4, start_date, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(invoice, 5, rent_price);
    sqlite3_bind_text(invoice, 6, invoice_status_for_date(start_date), -1,
                      SQLITE_TRANSIENT);
    if (sqlite3_step(invoice) != SQLITE_DONE) {
        sqlite3_finalize(invoice);
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }
    sqlite3_finalize(invoice);

    sqlite3_stmt *room = NULL;
    sqlite3_prepare_v2(db,
        "UPDATE rooms SET status='OCCUPIED' WHERE id=?",
        -1, &room, NULL);
    sqlite3_bind_int(room, 1, room_id);
    if (sqlite3_step(room) != SQLITE_DONE) {
        sqlite3_finalize(room);
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }
    sqlite3_finalize(room);

    sqlite3_exec(db, "COMMIT;", NULL, NULL, NULL);
    return tenant_id;
}

int tenant_finish(int id)
{
    if (id <= 0) return 0;
    sqlite3 *db = database_get();
    sqlite3_exec(db, "BEGIN;", NULL, NULL, NULL);

    sqlite3_stmt *lease = NULL;
    sqlite3_prepare_v2(db,
        "SELECT room_id FROM leases WHERE tenant_id=? AND status='ACTIVE'",
        -1, &lease, NULL);
    sqlite3_bind_int(lease, 1, id);
    int room_id = 0;
    if (sqlite3_step(lease) == SQLITE_ROW) room_id = sqlite3_column_int(lease, 0);
    sqlite3_finalize(lease);
    if (room_id <= 0) {
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }

    sqlite3_stmt *update = NULL;
    sqlite3_prepare_v2(db,
        "UPDATE leases SET status='FINISHED' WHERE tenant_id=? AND status='ACTIVE'",
        -1, &update, NULL);
    sqlite3_bind_int(update, 1, id);
    if (sqlite3_step(update) != SQLITE_DONE) {
        sqlite3_finalize(update);
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }
    sqlite3_finalize(update);

    sqlite3_prepare_v2(db,
        "UPDATE tenants SET status='INACTIVE' WHERE id=?", -1, &update, NULL);
    sqlite3_bind_int(update, 1, id);
    sqlite3_step(update);
    sqlite3_finalize(update);

    sqlite3_prepare_v2(db,
        "UPDATE rooms SET status='EMPTY' WHERE id=?", -1, &update, NULL);
    sqlite3_bind_int(update, 1, room_id);
    sqlite3_step(update);
    sqlite3_finalize(update);

    sqlite3_exec(db, "COMMIT;", NULL, NULL, NULL);
    return 1;
}
