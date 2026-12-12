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

Landing page publik: https://kostrack-virid.vercel.app/

Vercel menayangkan frontend statis dari folder `frontend/` sesuai konfigurasi `vercel.json`. Cakupan publik saat ini adalah landing page dan pratinjau dashboard. Dashboard interaktif serta API memerlukan backend C, yang tidak dijalankan oleh deployment Vercel ini.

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
