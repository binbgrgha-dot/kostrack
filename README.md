# KOSTRACK

Sistem manajemen kos berbasis web dengan backend C, SQLite, CivetWeb, dan Jansson.

## Prasyarat Windows

- MSYS2 UCRT64
- GCC
- SQLite3
- CivetWeb
- Jansson
- Make

## Instalasi

```powershell
winget install --id MSYS2.MSYS2 -e
C:\msys64\usr\bin\bash.exe -lc "pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-civetweb mingw-w64-ucrt-x86_64-jansson mingw-w64-ucrt-x86_64-sqlite3 make"
```

## Build dan Jalankan

```powershell
$env:PATH='C:\msys64\ucrt64\bin;C:\msys64\usr\bin;'+$env:PATH
Set-Location 'C:\alpro teori'
make clean
make
.\kostrack.exe
```

Buka `http://127.0.0.1:8080/`.

Server hanya menerima koneksi localhost dan menyimpan data permanen pada `database/kostrack.db`.

## Deployment Vercel

Vercel menayangkan frontend statis dari folder `frontend/`. Import repository ini ke Vercel; konfigurasi `vercel.json` mengatur output folder tersebut.

Backend C dan SQLite tidak berjalan di Vercel. Untuk API dan fitur pengelolaan, deploy backend ke layanan container terpisah memakai `Dockerfile` dan `render.yaml`. Jangan gunakan deployment demo untuk data penghuni sebenarnya karena autentikasi dan penyimpanan persisten hosting belum dikonfigurasi.

## API Utama

- `GET /api/dashboard`
- `GET /api/rooms`
- `POST /api/rooms`
- `PUT /api/rooms/{id}`
- `DELETE /api/rooms/{id}`
- `GET /api/tenants`
- `POST /api/tenants`
- `DELETE /api/tenants/{id}`
- `GET /api/invoices`
- `GET /api/invoices/upcoming`
- `GET /api/invoices/overdue`
- `POST /api/payments`
- `GET /api/payments`
- `GET /api/reports`
