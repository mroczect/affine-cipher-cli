# GalonKu Invoice Flow — Simulation

Simulasi end-to-end alur verifikasi invoice **GalonKu** (project PBL PHP + MySQL),
ditulis di C++ dengan tetap memanggil `cipher_tool` binary asli dari `src/`.

## Apa yang disimulasikan

**PHP side (agent)** — di GalonKu asli ada di `agent/invoice.php`:

- Ambil data order dari database
- Panggil `cipher_tool encrypt ORD<id> 15 4`
- Tempel token hasilnya di invoice

**PHP side (admin)** — di GalonKu asli ada di `admin/verifikasi_token.php`:

- Admin input token
- Panggil `cipher_tool decrypt <token> 15 4`
- Ekstrak ID dari hasil (`ORD<id>` → `<id>`)
- Cek order di database → VALID / INVALID

Program ini **meniru orkestrasi PHP tersebut**. Yang dilakukan C++ di sini:

- Parse `orders.txt` sebagai pengganti tabel `orders`
- Call `cipher_tool` lewat `popen()` — bukan mock, tapi exec nyata
- Cek prefix `ORD`, ekstrak ID, look-up tabel

## File

- `main.cpp` — driver simulasi
- `orders.txt` — simulasi `orders` table (CSV: id, customer, total, date)
- `Makefile` — build rules

## Prasyarat

Build `cipher_tool` dulu dari root repo:

    cd ../..
    make

## Build & run

    cd tests/galonku-flow
    make
    ./build/galonku_flow 42

### Mode

    ./build/galonku_flow <id_order>        # full flow: agent + admin
    ./build/galonku_flow --verify <token>  # admin-only verify

Contoh:

    ./build/galonku_flow 42
    ./build/galonku_flow --verify GZX42
    ./build/galonku_flow --verify HZX42    # tampered

## Expected output (order 42)

    [AGENT] Creating invoice for order #42
      Customer   : Wijaya Depot
      Total      : Rp 19000
      Invoice#   : INV-2026-11-17-42
      Token      : GZX42  (a=15, b=4)

    [ADMIN] Receives invoice, reads token: GZX42
      Decrypted : ORD42
      Extracted : order #42

    [ADMIN] VALID ✓

## Expected output (tampered token)

    ./build/galonku_flow --verify HZX42

    [ADMIN] Verifying token: HZX42
      Decrypted : VRD42
    [ADMIN] INVALID: prefix not 'ORD'

## Expected output (non-existent order)

    ./build/galonku_flow --verify GZX99

    [ADMIN] Verifying token: GZX99
      Decrypted : ORD99
      Extracted : order #99
    [ADMIN] INVALID: order #99 not found in database
      (Token forged, from wrong key, or non-existent order)

## Yang TIDAK disimulasikan

- File PHP asli (`agent/invoice.php`, `admin/verifikasi_token.php`) tidak di-run
- MySQL tidak disentuh — pakai `orders.txt`
- Login/session tidak ada

Tujuan simulasi: menunjukkan bahwa `cipher_tool` **integration-ready** —
output-nya sama dengan yang akan disimpan di invoice PHP, dan verify flow-nya
jalan dengan orkestrasi yang sama.

## Run all tests

    make test

Menjalankan 6 skenario: valid flow, valid token, tampered, garbage,
non-existent order, unknown order.
