# KOSTRACK - Database Design

## Tables

```sql
PRAGMA foreign_keys = ON;

CREATE TABLE rooms (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL UNIQUE,
    monthly_price INTEGER NOT NULL CHECK (monthly_price >= 0),
    status TEXT NOT NULL CHECK (status IN ('EMPTY','OCCUPIED')),
    description TEXT
);

CREATE TABLE tenants (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    full_name TEXT NOT NULL,
    phone TEXT NOT NULL,
    status TEXT NOT NULL CHECK (status IN ('ACTIVE','INACTIVE')),
    created_at TEXT NOT NULL
);

CREATE TABLE leases (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    tenant_id INTEGER NOT NULL,
    room_id INTEGER NOT NULL,
    start_date TEXT NOT NULL,
    duration_months INTEGER NOT NULL CHECK (duration_months IN (1,3,6,12)),
    rent_price INTEGER NOT NULL CHECK (rent_price >= 0),
    status TEXT NOT NULL CHECK (status IN ('ACTIVE','FINISHED','CANCELLED')),
    FOREIGN KEY (tenant_id) REFERENCES tenants(id),
    FOREIGN KEY (room_id) REFERENCES rooms(id)
);

CREATE TABLE invoices (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    lease_id INTEGER NOT NULL,
    period_start TEXT NOT NULL,
    period_end TEXT NOT NULL,
    due_date TEXT NOT NULL,
    amount INTEGER NOT NULL CHECK (amount >= 0),
    status TEXT NOT NULL CHECK (status IN (
        'UPCOMING','DUE_SOON','DUE_TODAY','OVERDUE','PAID'
    )),
    FOREIGN KEY (lease_id) REFERENCES leases(id)
);

CREATE TABLE payments (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    invoice_id INTEGER NOT NULL UNIQUE,
    tenant_id INTEGER NOT NULL,
    amount INTEGER NOT NULL CHECK (amount > 0),
    paid_at TEXT NOT NULL,
    method TEXT NOT NULL CHECK (method IN ('CASH','TRANSFER')),
    status TEXT NOT NULL CHECK (status IN ('COMPLETED','VOID')),
    FOREIGN KEY (invoice_id) REFERENCES invoices(id),
    FOREIGN KEY (tenant_id) REFERENCES tenants(id)
);
```

Catatan: contoh SQL ini adalah rancangan Phase 1. Implementasi aktual akan berada di `database/schema.sql` pada Phase 2.

## Relasi

- `rooms` 1 - banyak `leases` secara historis.
- `tenants` 1 - banyak `leases`.
- `leases` 1 - banyak `invoices`.
- `invoices` 1 - maksimal 1 `payments`.
- `payments` menyimpan `tenant_id` sebagai snapshot relasional agar riwayat tetap dapat dibaca jika data tenant dinonaktifkan.

## Index

```sql
CREATE INDEX idx_leases_room_active
    ON leases(room_id, status);

CREATE INDEX idx_invoices_due_date
    ON invoices(due_date);

CREATE INDEX idx_payments_paid_at
    ON payments(paid_at);

CREATE INDEX idx_tenants_status
    ON tenants(status);
```

## Unique Active Lease

SQLite tidak dapat menggunakan partial index pada field tenant saja dengan model ini secara langsung jika lease tetap disimpan sebagai riwayat. Implementasi akan menggunakan partial unique index untuk satu unit:

```sql
CREATE UNIQUE INDEX uq_one_active_lease_per_room
    ON leases(room_id)
    WHERE status = 'ACTIVE';
```

## Transaction Rules

- Menambah tenant: cek unit kosong, ubah room menjadi `OCCUPIED`, buat lease, dan buat invoice pertama dalam satu transaksi.
- Menonaktifkan tenant: ubah lease menjadi `FINISHED`, ubah room menjadi `EMPTY`, dan pertahankan semua invoice/payment dalam satu transaksi.
- Membayar invoice: cek status `PAID`, catat payment, ubah invoice menjadi `PAID`, lalu buat invoice berikutnya dalam satu transaksi.
- Menghapus room: hanya boleh jika tidak ada lease aktif dan tidak ada tenant aktif.
