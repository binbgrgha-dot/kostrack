#include "civetweb.h"
#include "jansson.h"
#include "database.h"
#include "date_utils.h"
#include "unit.h"
#include "tenant.h"
#include "payment.h"
#include "sorting.h"
#include "search.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static void send_json(struct mg_connection *conn, int status, json_t *json)
{
    char *text = json_dumps(json, JSON_COMPACT);
    char content_length[32];
    snprintf(content_length, sizeof(content_length), "%zu",
             text ? strlen(text) : (size_t)0);
    mg_response_header_start(conn, status);
    mg_response_header_add(conn, "Content-Type", "application/json; charset=utf-8", -1);
    mg_response_header_add(conn, "Content-Length", content_length, -1);
    mg_response_header_add(conn, "Access-Control-Allow-Origin", "*", -1);
    mg_response_header_add(conn, "Access-Control-Allow-Methods",
                           "GET, POST, PUT, DELETE, OPTIONS", -1);
    mg_response_header_add(conn, "Access-Control-Allow-Headers",
                           "Content-Type", -1);
    mg_response_header_add(conn, "X-Content-Type-Options", "nosniff", -1);
    mg_response_header_send(conn);
    if (text) {
        mg_write(conn, text, strlen(text));
        free(text);
    }
    json_decref(json);
}

static json_t *error_json(const char *message)
{
    json_t *root = json_object();
    json_object_set_new(root, "success", json_false());
    json_object_set_new(root, "message", json_string(message));
    return root;
}

static json_t *read_json_body(struct mg_connection *conn)
{
    const struct mg_request_info *info = mg_get_request_info(conn);
    long long length = info ? info->content_length : 0;
    if (length <= 0 || length > 1048576) return NULL;
    char *body = (char *)malloc((size_t)length + 1);
    if (!body) return NULL;
    size_t read = 0;
    while (read < (size_t)length) {
        int part = mg_read(conn, body + read, (size_t)length - read);
        if (part <= 0) break;
        read += (size_t)part;
    }
    body[read] = '\0';
    json_error_t error;
    json_t *json = json_loads(body, 0, &error);
    free(body);
    return json;
}

static int parse_id(const char *uri)
{
    const char *slash = strrchr(uri, '/');
    if (!slash) return 0;
    char *end = NULL;
    long id = strtol(slash + 1, &end, 10);
    if (!end || *end != '\0' || id <= 0) return 0;
    return (int)id;
}

static void add_room_json(json_t *array, const char *search_name)
{
    SearchItem search_items[256];
    size_t search_count = 0;
    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(database_get(),
        "SELECT id,name,monthly_price,status,COALESCE(description,'') "
        "FROM rooms ORDER BY id",
        -1, &stmt, NULL);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (search_count < 256) {
            search_items[search_count].id = sqlite3_column_int(stmt, 0);
            snprintf(search_items[search_count].name,
                     sizeof(search_items[search_count].name), "%s",
                     (const char *)sqlite3_column_text(stmt, 1));
            search_count++;
        }
    }
    sqlite3_finalize(stmt);

    sqlite3_prepare_v2(database_get(),
        "SELECT id,name,monthly_price,status,COALESCE(description,'') "
        "FROM rooms ORDER BY id",
        -1, &stmt, NULL);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (search_name && *search_name) {
            SearchItem item;
            item.id = sqlite3_column_int(stmt, 0);
            snprintf(item.name, sizeof(item.name), "%s",
                     (const char *)sqlite3_column_text(stmt, 1));
            if (linear_search_by_name(&item, 1, search_name) < 0) continue;
        }
        json_t *item = json_object();
        json_object_set_new(item, "id",
            json_integer(sqlite3_column_int(stmt, 0)));
        json_object_set_new(item, "name",
            json_string((const char *)sqlite3_column_text(stmt, 1)));
        json_object_set_new(item, "monthly_price",
            json_integer(sqlite3_column_int64(stmt, 2)));
        json_object_set_new(item, "status",
            json_string((const char *)sqlite3_column_text(stmt, 3)));
        json_object_set_new(item, "description",
            json_string((const char *)sqlite3_column_text(stmt, 4)));
        json_array_append_new(array, item);
    }
    sqlite3_finalize(stmt);
}

static void handle_rooms(struct mg_connection *conn,
                         const struct mg_request_info *info)
{
    if (strcmp(info->request_method, "GET") == 0) {
        json_t *root = json_object();
        json_t *array = json_array();
        char search_name[128] = "";
        if (info->query_string) {
            mg_get_var(info->query_string, strlen(info->query_string),
                       "search", search_name, sizeof(search_name));
        }
        add_room_json(array, search_name);
        json_object_set_new(root, "success", json_true());
        json_object_set_new(root, "data", array);
        send_json(conn, 200, root);
        return;
    }
    if (strcmp(info->request_method, "POST") == 0) {
        json_t *body = read_json_body(conn);
        if (!body) {
            send_json(conn, 400, error_json("Request JSON tidak valid"));
            return;
        }
        const char *name = json_string_value(json_object_get(body, "name"));
        const char *description =
            json_string_value(json_object_get(body, "description"));
        json_t *price_json = json_object_get(body, "monthly_price");
        long long price = price_json ? json_integer_value(price_json) : -1;
        if (!name || !*name || price < 0) {
            json_decref(body);
            send_json(conn, 400, error_json("Nama dan harga unit wajib valid"));
            return;
        }
        int ok = unit_create(name, price, description);
        json_decref(body);
        send_json(conn, ok ? 201 : 409,
                  ok ? json_pack("{s:b,s:s}", "success", 1, "message", "Unit berhasil ditambahkan")
                    : error_json("Unit gagal ditambahkan"));
        return;
    }
    if (strcmp(info->request_method, "PUT") == 0) {
        int id = parse_id(info->local_uri);
        json_t *body = read_json_body(conn);
        if (!body) {
            send_json(conn, 400, error_json("Request JSON tidak valid"));
            return;
        }
        const char *name = json_string_value(json_object_get(body, "name"));
        const char *description =
            json_string_value(json_object_get(body, "description"));
        json_t *price_json = json_object_get(body, "monthly_price");
        long long price = price_json ? json_integer_value(price_json) : -1;
        int ok = id > 0 && name && *name && price >= 0 &&
                 unit_update(id, name, price, description);
        json_decref(body);
        send_json(conn, ok ? 200 : 400,
                  ok ? json_pack("{s:b,s:s}", "success", 1, "message", "Unit berhasil diperbarui")
                    : error_json("Unit gagal diperbarui"));
        return;
    }
    if (strcmp(info->request_method, "DELETE") == 0) {
        int id = parse_id(info->local_uri);
        int ok = unit_delete(id);
        send_json(conn, ok ? 200 : 409,
                  ok ? json_pack("{s:b,s:s}", "success", 1, "message", "Unit berhasil dihapus")
                    : error_json("Unit terisi atau masih memiliki relasi aktif"));
        return;
    }
    send_json(conn, 405, error_json("Method tidak didukung"));
}

static void add_tenant_json(json_t *array)
{
    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(database_get(),
        "SELECT t.id,t.full_name,t.phone,t.status,"
        "COALESCE(r.name,''),COALESCE(r.id,0),"
        "COALESCE(l.start_date,''),COALESCE(l.duration_months,0),"
        "COALESCE(l.rent_price,0) "
        "FROM tenants t "
        "LEFT JOIN leases l ON l.tenant_id=t.id AND l.status='ACTIVE' "
        "LEFT JOIN rooms r ON r.id=l.room_id "
        "ORDER BY t.id",
        -1, &stmt, NULL);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        json_t *item = json_object();
        json_object_set_new(item, "id", json_integer(sqlite3_column_int(stmt, 0)));
        json_object_set_new(item, "full_name",
            json_string((const char *)sqlite3_column_text(stmt, 1)));
        json_object_set_new(item, "phone",
            json_string((const char *)sqlite3_column_text(stmt, 2)));
        json_object_set_new(item, "status",
            json_string((const char *)sqlite3_column_text(stmt, 3)));
        json_object_set_new(item, "room_name",
            json_string((const char *)sqlite3_column_text(stmt, 4)));
        json_object_set_new(item, "room_id", json_integer(sqlite3_column_int(stmt, 5)));
        json_object_set_new(item, "start_date",
            json_string((const char *)sqlite3_column_text(stmt, 6)));
        json_object_set_new(item, "duration_months",
            json_integer(sqlite3_column_int(stmt, 7)));
        json_object_set_new(item, "rent_price",
            json_integer(sqlite3_column_int64(stmt, 8)));
        json_array_append_new(array, item);
    }
    sqlite3_finalize(stmt);
}

static void handle_tenants(struct mg_connection *conn,
                           const struct mg_request_info *info)
{
    if (strcmp(info->request_method, "GET") == 0) {
        json_t *root = json_object();
        json_t *array = json_array();
        add_tenant_json(array);
        json_object_set_new(root, "success", json_true());
        json_object_set_new(root, "data", array);
        send_json(conn, 200, root);
        return;
    }
    if (strcmp(info->request_method, "POST") == 0) {
        json_t *body = read_json_body(conn);
        if (!body) {
            send_json(conn, 400, error_json("Request JSON tidak valid"));
            return;
        }
        const char *name = json_string_value(json_object_get(body, "full_name"));
        const char *phone = json_string_value(json_object_get(body, "phone"));
        const char *start = json_string_value(json_object_get(body, "start_date"));
        json_t *room_json = json_object_get(body, "room_id");
        json_t *duration_json = json_object_get(body, "duration_months");
        json_t *price_json = json_object_get(body, "rent_price");
        int ok = tenant_create(name, phone,
            room_json ? (int)json_integer_value(room_json) : 0,
            start,
            duration_json ? (int)json_integer_value(duration_json) : 0,
            price_json ? json_integer_value(price_json) : -1);
        json_decref(body);
        send_json(conn, ok ? 201 : 409,
                  ok ? json_pack("{s:b,s:s,s:i}", "success", 1, "message",
                                 "Penghuni berhasil ditambahkan", "tenant_id", ok)
                    : error_json("Unit tidak tersedia atau data penghuni tidak valid"));
        return;
    }
    if (strcmp(info->request_method, "DELETE") == 0) {
        int id = parse_id(info->local_uri);
        int ok = tenant_finish(id);
        send_json(conn, ok ? 200 : 409,
                  ok ? json_pack("{s:b,s:s}", "success", 1, "message",
                                 "Penghuni berhasil dinonaktifkan")
                    : error_json("Penghuni aktif tidak ditemukan"));
        return;
    }
    send_json(conn, 405, error_json("Method tidak didukung"));
}

static void update_invoice_statuses(void)
{
    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(database_get(),
        "SELECT id,due_date FROM invoices WHERE status!='PAID'",
        -1, &stmt, NULL);
    sqlite3_stmt *update = NULL;
    sqlite3_prepare_v2(database_get(),
        "UPDATE invoices SET status=? WHERE id=?",
        -1, &update, NULL);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        const char *due = (const char *)sqlite3_column_text(stmt, 1);
        sqlite3_reset(update);
        sqlite3_clear_bindings(update);
        sqlite3_bind_text(update, 1, invoice_status_for_date(due), -1,
                          SQLITE_TRANSIENT);
        sqlite3_bind_int(update, 2, id);
        sqlite3_step(update);
    }
    sqlite3_finalize(update);
    sqlite3_finalize(stmt);
}

static long long scalar_int(const char *sql)
{
    sqlite3_stmt *stmt = NULL;
    long long value = 0;
    if (sqlite3_prepare_v2(database_get(), sql, -1, &stmt, NULL) == SQLITE_OK &&
        sqlite3_step(stmt) == SQLITE_ROW) {
        value = sqlite3_column_int64(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return value;
}

static void handle_dashboard(struct mg_connection *conn)
{
    update_invoice_statuses();
    json_t *root = json_object();
    json_object_set_new(root, "success", json_true());

    json_object_set_new(root, "total_rooms",
        json_integer(scalar_int("SELECT COUNT(*) FROM rooms")));
    json_object_set_new(root, "occupied_rooms",
        json_integer(scalar_int("SELECT COUNT(*) FROM rooms WHERE status='OCCUPIED'")));
    json_object_set_new(root, "empty_rooms",
        json_integer(scalar_int("SELECT COUNT(*) FROM rooms WHERE status='EMPTY'")));
    json_object_set_new(root, "active_tenants",
        json_integer(scalar_int("SELECT COUNT(*) FROM tenants WHERE status='ACTIVE'")));
    json_object_set_new(root, "upcoming_invoices",
        json_integer(scalar_int("SELECT COUNT(*) FROM invoices WHERE status='UPCOMING'")));
    json_object_set_new(root, "due_soon",
        json_integer(scalar_int("SELECT COUNT(*) FROM invoices WHERE status='DUE_SOON'")));
    json_object_set_new(root, "due_today",
        json_integer(scalar_int("SELECT COUNT(*) FROM invoices WHERE status='DUE_TODAY'")));
    json_object_set_new(root, "overdue",
        json_integer(scalar_int("SELECT COUNT(*) FROM invoices WHERE status='OVERDUE'")));
    json_object_set_new(root, "total_income",
        json_integer(scalar_int("SELECT COALESCE(SUM(amount),0) FROM payments "
                                "WHERE status='COMPLETED'")));

    json_t *upcoming = json_array();
    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(database_get(),
        "SELECT i.id,t.full_name,r.name,i.due_date,i.amount,i.status "
        "FROM invoices i "
        "JOIN leases l ON l.id=i.lease_id "
        "JOIN tenants t ON t.id=l.tenant_id "
        "JOIN rooms r ON r.id=l.room_id "
        "WHERE i.status!='PAID' "
        "ORDER BY i.due_date LIMIT 5",
        -1, &stmt, NULL);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        json_t *item = json_object();
        json_object_set_new(item, "id", json_integer(sqlite3_column_int(stmt, 0)));
        json_object_set_new(item, "tenant",
            json_string((const char *)sqlite3_column_text(stmt, 1)));
        json_object_set_new(item, "room",
            json_string((const char *)sqlite3_column_text(stmt, 2)));
        json_object_set_new(item, "due_date",
            json_string((const char *)sqlite3_column_text(stmt, 3)));
        json_object_set_new(item, "amount",
            json_integer(sqlite3_column_int64(stmt, 4)));
        json_object_set_new(item, "status",
            json_string((const char *)sqlite3_column_text(stmt, 5)));
        json_array_append_new(upcoming, item);
    }
    sqlite3_finalize(stmt);
    json_object_set_new(root, "closest_invoices", upcoming);

    json_t *payments = json_array();
    sqlite3_prepare_v2(database_get(),
        "SELECT p.id,t.full_name,r.name,p.amount,p.paid_at,p.method "
        "FROM payments p "
        "JOIN tenants t ON t.id=p.tenant_id "
        "JOIN invoices i ON i.id=p.invoice_id "
        "JOIN leases l ON l.id=i.lease_id "
        "JOIN rooms r ON r.id=l.room_id "
        "WHERE p.status='COMPLETED' "
        "ORDER BY p.paid_at DESC,p.id DESC LIMIT 5",
        -1, &stmt, NULL);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        json_t *item = json_object();
        json_object_set_new(item, "id", json_integer(sqlite3_column_int(stmt, 0)));
        json_object_set_new(item, "tenant",
            json_string((const char *)sqlite3_column_text(stmt, 1)));
        json_object_set_new(item, "room",
            json_string((const char *)sqlite3_column_text(stmt, 2)));
        json_object_set_new(item, "amount",
            json_integer(sqlite3_column_int64(stmt, 3)));
        json_object_set_new(item, "paid_at",
            json_string((const char *)sqlite3_column_text(stmt, 4)));
        json_object_set_new(item, "method",
            json_string((const char *)sqlite3_column_text(stmt, 5)));
        json_array_append_new(payments, item);
    }
    sqlite3_finalize(stmt);
    json_object_set_new(root, "recent_payments", payments);
    send_json(conn, 200, root);
}

static void add_invoice_json(json_t *array, const char *filter)
{
    char sql[512];
    snprintf(sql, sizeof(sql),
        "SELECT i.id,t.full_name,r.name,i.period_start,i.period_end,"
        "i.due_date,i.amount,i.status "
        "FROM invoices i "
        "JOIN leases l ON l.id=i.lease_id "
        "JOIN tenants t ON t.id=l.tenant_id "
        "JOIN rooms r ON r.id=l.room_id "
        "WHERE i.status %s "
        "ORDER BY i.due_date",
        filter);
    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(database_get(), sql, -1, &stmt, NULL);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        json_t *item = json_object();
        json_object_set_new(item, "id", json_integer(sqlite3_column_int(stmt, 0)));
        json_object_set_new(item, "tenant",
            json_string((const char *)sqlite3_column_text(stmt, 1)));
        json_object_set_new(item, "room",
            json_string((const char *)sqlite3_column_text(stmt, 2)));
        json_object_set_new(item, "period_start",
            json_string((const char *)sqlite3_column_text(stmt, 3)));
        json_object_set_new(item, "period_end",
            json_string((const char *)sqlite3_column_text(stmt, 4)));
        json_object_set_new(item, "due_date",
            json_string((const char *)sqlite3_column_text(stmt, 5)));
        json_object_set_new(item, "amount",
            json_integer(sqlite3_column_int64(stmt, 6)));
        json_object_set_new(item, "status",
            json_string((const char *)sqlite3_column_text(stmt, 7)));
        json_array_append_new(array, item);
    }
    sqlite3_finalize(stmt);
}

static void handle_invoices(struct mg_connection *conn,
                            const struct mg_request_info *info)
{
    update_invoice_statuses();
    InvoiceSortItem sorted_items[256];
    size_t sorted_count = 0;
    sqlite3_stmt *sort_stmt = NULL;
    sqlite3_prepare_v2(database_get(),
        "SELECT id,due_date FROM invoices WHERE status!='PAID' "
        "ORDER BY id",
        -1, &sort_stmt, NULL);
    while (sqlite3_step(sort_stmt) == SQLITE_ROW &&
           sorted_count < sizeof(sorted_items) / sizeof(sorted_items[0])) {
        sorted_items[sorted_count].id = sqlite3_column_int(sort_stmt, 0);
        snprintf(sorted_items[sorted_count].due_date,
                 sizeof(sorted_items[sorted_count].due_date), "%s",
                 (const char *)sqlite3_column_text(sort_stmt, 1));
        sorted_count++;
    }
    sqlite3_finalize(sort_stmt);
    bubble_sort_invoices(sorted_items, sorted_count);

    json_t *array = json_array();
    const char *uri = info->local_uri;
    if (strstr(uri, "/upcoming")) {
        add_invoice_json(array, "IN ('UPCOMING','DUE_SOON','DUE_TODAY')");
    } else if (strstr(uri, "/overdue")) {
        add_invoice_json(array, "= 'OVERDUE'");
    } else {
        add_invoice_json(array, "!='INVALID'");
    }
    json_t *root = json_object();
    json_object_set_new(root, "success", json_true());
    json_object_set_new(root, "data", array);
    send_json(conn, 200, root);
}

static void handle_payments(struct mg_connection *conn,
                            const struct mg_request_info *info)
{
    if (strcmp(info->request_method, "POST") == 0) {
        json_t *body = read_json_body(conn);
        if (!body) {
            send_json(conn, 400, error_json("Request JSON tidak valid"));
            return;
        }
        json_t *invoice_json = json_object_get(body, "invoice_id");
        json_t *amount_json = json_object_get(body, "amount");
        const char *paid_at = json_string_value(json_object_get(body, "paid_at"));
        const char *method = json_string_value(json_object_get(body, "method"));
        int ok = payment_create(
            invoice_json ? (int)json_integer_value(invoice_json) : 0,
            amount_json ? json_integer_value(amount_json) : 0,
            paid_at,
            method);
        json_decref(body);
        send_json(conn, ok ? 201 : 409,
                  ok ? json_pack("{s:b,s:s,s:i}", "success", 1, "message",
                                 "Pembayaran berhasil dicatat", "payment_id", ok)
                    : error_json("Pembayaran tidak valid, tagihan lunas, atau jumlah tidak sesuai"));
        return;
    }

    json_t *array = json_array();
    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(database_get(),
        "SELECT p.id,t.full_name,r.name,i.period_start,i.period_end,"
        "p.amount,p.paid_at,p.method,p.status "
        "FROM payments p "
        "JOIN tenants t ON t.id=p.tenant_id "
        "JOIN invoices i ON i.id=p.invoice_id "
        "JOIN leases l ON l.id=i.lease_id "
        "JOIN rooms r ON r.id=l.room_id "
        "ORDER BY p.paid_at DESC,p.id DESC",
        -1, &stmt, NULL);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        json_t *item = json_object();
        json_object_set_new(item, "id", json_integer(sqlite3_column_int(stmt, 0)));
        json_object_set_new(item, "tenant",
            json_string((const char *)sqlite3_column_text(stmt, 1)));
        json_object_set_new(item, "room",
            json_string((const char *)sqlite3_column_text(stmt, 2)));
        json_object_set_new(item, "period_start",
            json_string((const char *)sqlite3_column_text(stmt, 3)));
        json_object_set_new(item, "period_end",
            json_string((const char *)sqlite3_column_text(stmt, 4)));
        json_object_set_new(item, "amount",
            json_integer(sqlite3_column_int64(stmt, 5)));
        json_object_set_new(item, "paid_at",
            json_string((const char *)sqlite3_column_text(stmt, 6)));
        json_object_set_new(item, "method",
            json_string((const char *)sqlite3_column_text(stmt, 7)));
        json_object_set_new(item, "status",
            json_string((const char *)sqlite3_column_text(stmt, 8)));
        json_array_append_new(array, item);
    }
    sqlite3_finalize(stmt);
    json_t *root = json_object();
    json_object_set_new(root, "success", json_true());
    json_object_set_new(root, "data", array);
    send_json(conn, 200, root);
}

static void handle_reports(struct mg_connection *conn)
{
    update_invoice_statuses();
    json_t *root = json_object();
    json_object_set_new(root, "success", json_true());
    json_object_set_new(root, "total_income",
        json_integer(scalar_int("SELECT COALESCE(SUM(amount),0) FROM payments "
                                "WHERE status='COMPLETED'")));
    json_object_set_new(root, "paid_count",
        json_integer(scalar_int("SELECT COUNT(*) FROM payments "
                                "WHERE status='COMPLETED'")));
    json_object_set_new(root, "pending_count",
        json_integer(scalar_int("SELECT COUNT(*) FROM invoices "
                                "WHERE status!='PAID'")));
    json_object_set_new(root, "overdue_count",
        json_integer(scalar_int("SELECT COUNT(*) FROM invoices "
                                "WHERE status='OVERDUE'")));

    json_t *monthly = json_array();
    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(database_get(),
        "SELECT substr(paid_at,1,7),SUM(amount),COUNT(*) "
        "FROM payments WHERE status='COMPLETED' "
        "GROUP BY substr(paid_at,1,7) ORDER BY 1",
        -1, &stmt, NULL);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        json_t *item = json_object();
        json_object_set_new(item, "month",
            json_string((const char *)sqlite3_column_text(stmt, 0)));
        json_object_set_new(item, "income",
            json_integer(sqlite3_column_int64(stmt, 1)));
        json_object_set_new(item, "count",
            json_integer(sqlite3_column_int(stmt, 2)));
        json_array_append_new(monthly, item);
    }
    sqlite3_finalize(stmt);
    json_object_set_new(root, "monthly", monthly);
    send_json(conn, 200, root);
}

static int api_handler(struct mg_connection *conn, void *ignored)
{
    (void)ignored;
    const struct mg_request_info *info = mg_get_request_info(conn);
    const char *uri = info ? info->local_uri : "";

    if (strcmp(info->request_method, "OPTIONS") == 0) {
        mg_response_header_start(conn, 204);
        mg_response_header_add(conn, "Access-Control-Allow-Origin", "*", -1);
        mg_response_header_add(conn, "Access-Control-Allow-Methods",
                               "GET, POST, PUT, DELETE, OPTIONS", -1);
        mg_response_header_add(conn, "Access-Control-Allow-Headers",
                               "Content-Type", -1);
        mg_response_header_add(conn, "Content-Length", "0", -1);
        mg_response_header_send(conn);
        return 1;
    }
    if (strcmp(uri, "/api/dashboard") == 0) {
        handle_dashboard(conn);
        return 1;
    }
    if (strncmp(uri, "/api/rooms", 10) == 0) {
        handle_rooms(conn, info);
        return 1;
    }
    if (strncmp(uri, "/api/tenants", 12) == 0) {
        handle_tenants(conn, info);
        return 1;
    }
    if (strncmp(uri, "/api/invoices", 13) == 0) {
        handle_invoices(conn, info);
        return 1;
    }
    if (strncmp(uri, "/api/payments", 13) == 0) {
        handle_payments(conn, info);
        return 1;
    }
    if (strcmp(uri, "/api/reports") == 0) {
        handle_reports(conn);
        return 1;
    }
    send_json(conn, 404, error_json("Endpoint tidak ditemukan"));
    return 1;
}

struct mg_context *server_start(void)
{
    char listening_address[128];
    const char *port = getenv("PORT");
    if (!port || !*port) port = "8080";
    snprintf(listening_address, sizeof(listening_address),
             "0.0.0.0:%s", port);
    const char *options[] = {
        "listening_ports", listening_address,
        "document_root", "frontend",
        "enable_directory_listing", "no",
        NULL
    };
    struct mg_callbacks callbacks;
    memset(&callbacks, 0, sizeof(callbacks));
    struct mg_context *ctx = mg_start(&callbacks, NULL, options);
    if (ctx) {
        mg_set_request_handler(ctx, "/api/", api_handler, NULL);
    }
    return ctx;
}
