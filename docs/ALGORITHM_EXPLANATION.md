# KOSTRACK - Algorithm and C Concept Mapping

## 1. Bubble Sort

Bubble Sort digunakan untuk mengurutkan array `Invoice` berdasarkan `due_date` dari paling awal.

Operasi pertukaran membandingkan dua invoice berurutan dan menukar bila tanggal jatuh tempo di kanan lebih kecil dari kiri. Kompleksitas waktu rata-rata dan terburuk adalah O(n^2); data sedikit sehingga sederhana untuk pembelajaran dan kebutuhan dashboard.

Fungsi implementasi Phase 2:

```c
void bubble_sort_invoices(Invoice *invoices, size_t count);
```

## 2. Linear Search

Linear Search digunakan pada pencarian nama atau ID room dan tenant.

- Pencarian ID membandingkan setiap `id`.
- Pencarian nama membandingkan substring nama secara case-insensitive.
- Kompleksitas O(n).

Fungsi implementasi Phase 2:

```c
int linear_search_room_by_id(const Room *rooms, size_t count, int id);
int linear_search_tenant_by_name(const Tenant *tenants, size_t count,
                                  const char *name);
```

## 3. Binary Search Tree

BST menjadi modul pembelajaran tambahan untuk indeks pencarian unit berdasarkan ID. Database SQLite tetap menjadi penyimpanan utama. Implementasi tidak menggantikan query database.

Fungsi yang direncanakan:

- `bst_insert`
- `bst_search`
- `bst_destroy`

## 4. Perhitungan Tanggal

Tanggal disimpan sebagai `YYYY-MM-DD`.

Aturan anchor:

1. Ambil tanggal mulai sewa sebagai anchor.
2. Untuk periode ke-n, hitung tahun dan bulan target.
3. Tentukan hari maksimum bulan target.
4. Jika anchor berada pada 29-31 dan bulan target lebih pendek, gunakan hari terakhir bulan.
5. Untuk bulan berikutnya, selalu kembali ke anchor asli, bukan memakai hari tanggal sebelumnya.

Contoh:

- Anchor 31 Januari.
- 1 bulan berikutnya: 28 Februari atau 29 Februari pada tahun kabisat.
- 2 bulan berikutnya: 31 Maret.
- Tidak boleh menghasilkan 28 Maret sebagai akibat pembulatan berulang.

Status invoice dihitung:

- Lebih dari 7 hari sebelum due: `UPCOMING`
- 1 sampai 7 hari sebelum due: `DUE_SOON`
- Tanggal sama dengan due: `DUE_TODAY`
- Setelah due: `OVERDUE`
- Pembayaran berhasil: `PAID`
