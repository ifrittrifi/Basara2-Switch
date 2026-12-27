# Basara2-Switch

Port Sengoku Basara 2 Heroes Double Pack (Wii, `RBSJ08`, terjemahan Inggris) ke Nintendo Switch lewat rekompilasi statis.
Acuan: [Rune-Frontier](https://github.com/ifrittrifi/Rune-Frontier) dan [Inazuma-Switch](https://github.com/ifrittrifi/Inazuma-Switch).
Perender: [MesaBO2-Switch](https://github.com/ifrittrifi/MesaBO2-Switch).
**Repo ini harus tetap private: akan berisi kode game.**

Status: menunggu `main.dol`. Belum ada yang bisa dibangun.

| Berkas | Guna |
|---|---|
| `tools/ambil_data.sh` | Termux: ekstrak WBFS, kemas kode game dan daftar isi disc |
| `tools/cari_simbol.py` | cari alamat fungsi dan variabel SDK di `main.dol`, dicocokkan dengan Inazuma |
