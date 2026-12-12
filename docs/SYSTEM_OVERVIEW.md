# KOSTRACK - System Overview

## 1. Analisis Kebutuhan

KOSTRACK dibangun untuk pemilik kos yang perlu mengelola:

- Unit kos dan status ketersediaannya.
- Penghuni aktif beserta masa sewa.
- Tagihan, jatuh tempo, dan pembayaran.
- Riwayat pembayaran yang tetap tersimpan.
- Ringkasan operasional dan laporan pemasukan.

Aturan domain utama:

1. Satu unit hanya dapat memiliki satu penghuni aktif.
2. Penghapusan unit dibatasi jika unit terisi atau masih memiliki relasi aktif.
3. Pembayaran hanya dapat dicatat sekali untuk satu tagihan yang belum lunas.
4. Pemasukan dihitung dari transaksi pembayaran lunas, bukan dari tagihan.
5. Jatuh tempo dihitung dari tanggal mulai sewa sebagai anchor, bukan dari tanggal pencatatan pembayaran.
6. Perubahan status penghuni dan unit harus konsisten dalam satu transaksi database.

## 2. Arsitektur Aplikasi

```text
Browser (HTML/CSS/JavaScript)
           |
           | HTTP JSON /api/*
           v
HTTP API Server C
           |
           +-- Controllers / route handlers
           +-- Room / tenant / payment modules
           +-- Date, sorting, searching, BST modules
           |
           v
SQLite database
```

JavaScript tidak menjalankan logika bisnis C. Frontend hanya melakukan rendering, validasi dasar, dan request HTTP. Validasi relasi, tanggal, nominal, dan status tetap dijalankan ulang oleh backend C.

## 3. Diagram Alur Sistem

```text
[Buka aplikasi]
      |
      v
[GET /api/dashboard] --> [Hitung status invoice] --> [Query SQLite]
      |                                                  |
      v                                                  v
[Render dashboard]                            [Kembalikan JSON]

[Tambah penghuni]
      |
      v
[POST /api/tenants] -> [Validasi input] -> [Cek unit tersedia]
      |                                         |
      |                                         +--> [Transaksi SQLite]
      |                                                 |
      |                                                 +--> [Buat lease]
      |                                                 +--> [Buat invoice pertama]
      |                                                 +--> [Set unit terisi]
      v
[Respons JSON]

[Catat pembayaran]
      |
      v
[POST /api/payments] -> [Validasi invoice] -> [Cek invoice belum lunas]
      |                                              |
      |                                              +--> [Transaksi SQLite]
      |                                              +--> [Simpan payment]
      |                                              +--> [Set invoice lunas]
      |                                              +--> [Buat invoice periode berikutnya]
      v
[Kembalikan transaksi baru]
```

## 4. Struktur Folder Final

```text
KOSTRACK/
|-- backend/
|   |-- main.c
|   |-- server.c
|   |-- unit.c
|   |-- tenant.c
|   |-- payment.c
|   |-- sorting.c
|   |-- search.c
|   |-- tree.c
|   |-- database.c
|   `-- date_utils.c
|-- include/
|   |-- unit.h
|   |-- tenant.h
|   |-- payment.h
|   |-- sorting.h
|   |-- search.h
|   |-- tree.h
|   |-- database.h
|   `-- date_utils.h
|-- frontend/
|   |-- index.html
|   |-- units.html
|   |-- tenants.html
|   |-- payments.html
|   |-- history.html
|   |-- reports.html
|   |-- css/style.css
|   `-- js/app.js
|-- database/
|   |-- schema.sql
|   `-- seed.sql
|-- tests/
|   |-- test_sorting.c
|   |-- test_search.c
|   |-- test_date.c
|   `-- test_payment.c
|-- docs/
|   |-- SYSTEM_OVERVIEW.md
|   |-- DATABASE_DESIGN.md
|   |-- ALGORITHM_EXPLANATION.md
|   `-- TESTING_REPORT.md
|-- Makefile
|-- README.md
`-- .gitignore
```

Struktur ini disesuaikan dengan kebutuhan MVP; JavaScript modular dapat ditambah berdasarkan halaman setelah backend stabil.

## 5. Pemetaan Konsep C

| Konsep C | Implementasi |
|---|---|
| Struct | Room, Tenant, Lease, Invoice, Payment |
| Array/koleksi | Array hasil query dashboard dan daftar invoice |
| Function | Fungsi CRUD, pencarian, pembayaran, dan API |
| Percabangan | Validasi input, status unit, status invoice |
| Perulangan | Render daftar, pencarian, pemrosesan query |
| Bubble Sort | Mengurutkan Invoice berdasarkan due_date secara ascending |
| Linear Search | Mencari room/tenant berdasarkan ID atau nama |
| BST | Indeks pembelajaran pencarian room berdasarkan ID |
| Database I/O | SQLite prepared statements dan transaksi |

## 6. Dependensi dan Lisensi

| Dependensi | Peran | Lisensi yang akan didokumentasikan |
|---|---|---|
| GCC/MinGW-w64 | Compiler C | GCC runtime/toolchain |
| SQLite3 | Penyimpanan dan SQL | Public Domain |
| CivetWeb | HTTP server/library C | MIT |
| Jansson | Parsing dan serialisasi JSON | MIT |

Asumsi pilihan paling sederhana untuk Windows: server executable C yang menayangkan folder `frontend/`, membuka port lokal, dan menyediakan endpoint JSON. Default bind adalah `127.0.0.1`.

## 7. Risiko dan Solusi

| Risiko | Dampak | Solusi |
|---|---|---|
| Compiler belum ada di PATH | Build tidak dapat dijalankan | Siapkan MinGW-w64 atau MSYS2 pada Phase 2 |
| SQLite CLI belum ada | Inisialisasi mudah gagal | Link library SQLite; gunakan schema melalui sqlite3_exec jika shell tidak tersedia |
| HTTP/JSON library belum tersedia | API tidak dapat ditulis aman | Gunakan CivetWeb dan Jansson, bukan parser HTTP/JSON buatan manual |
| Perhitungan akhir bulan salah | Jatuh tempo bergeser | Gunakan anchor tanggal dan logic clamp ke hari terakhir bulan |
| Data pembayaran ganda | Saldo menjadi tidak konsisten | Unique constraint pada payments.invoice_id dan cek status dalam transaksi |
| Concurrent update | Dua unit bisa menerima penghuni aktif | Cek dan update room dalam transaksi database |
| Waktu sistem berbeda | Status berubah tidak konsisten | Gunakan tanggal lokal server dan fungsi date_utils terpusat |

## 8. Rencana Implementasi Bertahap

1. **Phase 2A:** database schema, SQLite wrapper, date utilities, dan unit tests tanggal.
2. **Phase 2B:** struct, room CRUD, tenant CRUD, searching, sorting, dan room status.
3. **Phase 2C:** invoices, pembayaran atomic, riwayat, dashboard, dan reports.
4. **Phase 2D:** HTTP routing CivetWeb dengan respons JSON Jansson.
5. **Phase 3:** frontend sesuai referensi screenshot, dengan sidebar dan halaman data.
6. **Phase 4:** integrasi API dan validasi end-to-end.
7. **Phase 5:** warning compile, test suite, security audit, dan responsivitas.
8. **Phase 6:** dokumentasi instalasi, algoritma, database, dan hasil test.

## 9. Kriteria Pengujian Awal

- Room kosong dapat ditambah, diubah, dan dihapus.
- Room terisi tidak dapat dihapus.
- Satu room tidak dapat memiliki dua tenant aktif.
- Perhitungan tanggal mendukung 1/3/6/12 bulan, akhir bulan, kabisat, dan pergantian tahun.
- Pembayaran ganda ditolak.
- Pembayaran berhasil membuat invoice periode berikutnya.
- Bubble Sort menghasilkan urutan due date menaik untuk data acak dan kosong.
- Linear Search menemukan dan tidak menemukan data dengan benar.
- Database mempertahankan data setelah restart.
- Semua endpoint mengembalikan JSON dan HTTP status yang sesuai.

## 10. Kondisi Lingkungan Awal

Hasil pemeriksaan workspace:

- `kost.c` ditemukan tetapi berukuran 0 byte.
- Workspace belum berupa repository Git.
- GCC/Clang/MSVC tidak tersedia di PATH.
- SQLite CLI tidak tersedia di PATH.
- Make tidak tersedia di PATH.
- `curl.exe` tersedia.
- Instalasi library HTTP/JSON dan compiler belum dilakukan.
