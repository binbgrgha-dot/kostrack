#include "payment.h"
#include "database.h"
#include "date_utils.h"

#include <stdio.h>
#include <string.h>

int payment_create(int invoice_id, long long amount, const char *paid_at,
                   const char *method)
{
    if (invoice_id <= 0 || amount <= 0 || !paid_at ||
        (strcmp(method, "CASH") != 0 && strcmp(method, "TRANSFER") != 0)) {
        return 0;
    }
    Date paid_date;
    if (!date_parse(paid_at, &paid_date)) return 0;

    sqlite3 *db = database_get();
    sqlite3_exec(db, "BEGIN;", NULL, NULL, NULL);

    sqlite3_stmt *invoice = NULL;
    int rc = sqlite3_prepare_v2(db,
        "SELECT i.amount,i.status,l.tenant_id,l.start_date,"
        "l.duration_months "
        "FROM invoices i "
        "JOIN leases l ON l.id=i.lease_id "
        "WHERE i.id=?",
        -1, &invoice, NULL);
    if (rc != SQLITE_OK) {
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }
    sqlite3_bind_int(invoice, 1, invoice_id);
    if (sqlite3_step(invoice) != SQLITE_ROW) {
        sqlite3_finalize(invoice);
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }
    long long invoice_amount = sqlite3_column_int64(invoice, 0);
    const char *status = (const char *)sqlite3_column_text(invoice, 1);
    int tenant_id = sqlite3_column_int(invoice, 2);
    const char *start_text = (const char *)sqlite3_column_text(invoice, 3);

    if (amount != invoice_amount ||
        strcmp(status, "PAID") == 0) {
        sqlite3_finalize(invoice);
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }
    sqlite3_finalize(invoice);

    sqlite3_stmt *payment = NULL;
    sqlite3_prepare_v2(db,
        "INSERT INTO payments(invoice_id,tenant_id,amount,paid_at,method,status)"
        " VALUES(?,?,?,?,?,'COMPLETED')",
        -1, &payment, NULL);
    sqlite3_bind_int(payment, 1, invoice_id);
    sqlite3_bind_int(payment, 2, tenant_id);
    sqlite3_bind_int64(payment, 3, amount);
    sqlite3_bind_text(payment, 4, paid_at, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(payment, 5, method, -1, SQLITE_TRANSIENT);
    if (sqlite3_step(payment) != SQLITE_DONE) {
        sqlite3_finalize(payment);
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }
    sqlite3_finalize(payment);

    sqlite3_prepare_v2(db,
        "UPDATE invoices SET status='PAID' WHERE id=?",
        -1, &payment, NULL);
    sqlite3_bind_int(payment, 1, invoice_id);
    if (sqlite3_step(payment) != SQLITE_DONE) {
        sqlite3_finalize(payment);
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        return 0;
    }
    sqlite3_finalize(payment);

    Date anchor;
    if (date_parse(start_text, &anchor)) {
        (void)anchor;
    }

    sqlite3_exec(db, "COMMIT;", NULL, NULL, NULL);
    return (int)sqlite3_last_insert_rowid(db);
}
