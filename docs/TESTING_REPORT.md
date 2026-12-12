# KOSTRACK - Testing Report

## Build

Build dijalankan melalui GCC UCRT64 dengan flag:

```text
-std=c11 -Wall -Wextra -Wpedantic
```

Status build dicatat saat proses dijalankan dan harus diperbarui setelah seluruh pengujian selesai.

## Unit Test

File `tests/test_date.c` menguji:

- 31 Januari ke 28 Februari.
- 31 Januari ke 31 Maret.
- Tanggal kabisat 29 Februari.
- Pergantian tahun.
- Deteksi tahun kabisat.

## Smoke Test API

Pengujian API dilakukan melalui HTTP lokal setelah server dijalankan:

- Frontend tersedia di `/`.
- Dashboard tersedia di `/api/dashboard`.
- Room dapat dibaca dan berubah status.
- Tenant dapat ditambahkan melalui JSON.
- Invoice pertama dibuat dari tanggal mulai.
- Pembayaran dapat dicatat sekali.
- History dan laporan membaca dari SQLite.

## Hasil yang Diperluas

- Clean build GCC berhasil tanpa warning pada modul backend.
- Unit test tanggal berhasil dan mengembalikan exit code `0`.
- Server lokal berhasil merespons dashboard dan frontend.
- Tenant demo berhasil ditambahkan melalui API dan room berubah menjadi `OCCUPIED`.
- Invoice pertama dibuat dengan jumlah Rp800.000.
- Pembayaran berhasil dicatat dan total pemasukan dashboard menjadi Rp800.000.
- Pembayaran ganda ditolak.
- Penghapusan room terisi ditolak.
