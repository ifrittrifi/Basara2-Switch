# Basara2-Switch

Port Sengoku Basara 2 Heroes Double Pack (Wii, `RBSJ08`, terjemahan Inggris) ke Nintendo Switch lewat rekompilasi statis.
Acuan: [Rune-Frontier](https://github.com/ifrittrifi/Rune-Frontier) dan [Inazuma-Switch](https://github.com/ifrittrifi/Inazuma-Switch).
Perender: [MesaBO2-Switch](https://github.com/ifrittrifi/MesaBO2-Switch).
**Repo ini harus tetap private: akan berisi kode game.**

Status: tahap simulasi. NRO belum diuji.

| Berkas | Guna |
|---|---|
| `main.dol`, `basara2.yml`, `basara2-map.txt` | kode game, setelan dan peta fungsi untuk penerjemah |
| `runtime/` | pengganti perangkat Wii; `alamat.h` dan `hooks.inc` berisi alamat khusus game ini |
| `sim/` | simulasi PC |
| `tools/ambil_data.sh`, `ambil_uji.py` | Termux: ekstrak WBFS, kemas data uji |
| `tools/cari_simbol.py`, `buat_peta.py` | cari alamat SDK, buat peta fungsi |

Workflow (semua manual): `full-build`, `no-cache-build`, `translate`.

## Cheat

Diatur di `config.ini` bagian `[cheat]` (dibuat otomatis saat pertama dijalankan).

- `regen_health`, `regen_musou`, `regen_rage`: persen dari nilai maksimum yang diisi tiap `regen_cooldown` (`10` = 10%), `false` = mati. `regen_rage` = stok Hero Time.
- `regen_cooldown`: jeda antar pengisian semua regen dalam detik, boleh pecahan (`0.5`); `false` = 0.1 detik.
- `unlock_all_equipment`, `unlock_all_stage`, `unlock_all_costume`, `all_character_max`, `all_weapon_max`: `true` / `false`.
- `camera_distance`: jarak kamera ke karakter saat bermain, 25 sampai 100 (aslinya 42), `false` = mati. Angka di luar itu otomatis memakai batas terdekat.
- `aggressive_enemy`: nyawa dan damage musuh tidak berubah.
  - `false`: mati.
  - `aggressive`: prajurit musuh lebih banyak dan lebih sering menyerang, bos memakai AI tingkat Ultimate.
  - `extreme`: seperti `aggressive`, dan begitu pemain masuk jarak kejar musuh, musuh langsung maju menyerang tanpa batas jumlah pengejar maupun penyerang, dengan jeda 1 detik.
- `gold`: nominal 1 - 9999999, dipasang tiap game dibuka atau save dimuat; `false` = mati.
