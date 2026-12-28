// Membaca config.ini di folder NRO; dibuat otomatis bila belum ada.
#include "config.h"
#include "host.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>

static const char kGold[] = "# gold: isi nominal 1 - 9999999, dipasang tiap game dibuka atau save dimuat; false = mati\ngold = false\n";
static const char kAgresif[] =
    "# aggressive_enemy: false = mati; aggressive = musuh dan bos lebih sering menyerang; extreme = begitu pemain masuk\n"
    "# jarak kejar musuh, musuh langsung maju menyerang tanpa menunggu giliran, jeda 1 detik. Nyawa dan damage musuh tidak berubah\n"
    "aggressive_enemy = false\n";
constexpr int kKameraMin = 25, kKameraMaks = 100;
static const char kKamera[] =
    "# camera_distance: jarak kamera ke karakter, 25 - 100 (aslinya 42); di luar itu dipakai batas terdekat; false = mati\n"
    "camera_distance = false\n";
static const char kJeda[] =
    "# regen_cooldown: jeda antar pengisian semua regen, dalam detik (boleh pecahan, misalnya 0.5); false = 0.1 detik\n"
    "regen_cooldown = false\n";
static const char kCheat[] =
    "\n[cheat]\n"
    "# regen: persen dari nilai maksimum yang diisi tiap regen_cooldown, misalnya 10 = 10%; false = mati\n"
    "# regen_rage = stok Hero Time (lingkaran di kiri wajah)\n"
    "regen_health = false\nregen_musou = false\nregen_rage = false\n"
    "# true / false. Menjadi permanen bila game disimpan\n"
    "unlock_all_equipment = false\nunlock_all_stage = false\nunlock_all_costume = false\n"
    "all_character_max = false\nall_weapon_max = false\n";

static bool ya(const char *v) { return !strcmp(v, "1") || !strcmp(v, "true"); }
static double jeda(char *v) {   // detik; "false", 0, atau bukan angka = 0,1
    if (char *p = strchr(v, ',')) *p = '.';
    const double n = atof(v);
    return n > 0 ? std::min(n, 3600.0) : 0.1;
}
static double persen(const char *v) { return std::clamp(atof(v), 0.0, 100.0); }   // "false" = 0

// Penjelasan aggressive_enemy versi lama (true / false) di config.ini yang sudah ada diganti; true menjadi aggressive
static void agresif_baru(std::string &isi) {
    const size_t awal = isi.find("# musuh dan bos lebih sering menyerang (true / false)");
    const size_t kunci = awal == std::string::npos ? awal : isi.find("aggressive_enemy", awal);
    if (kunci == std::string::npos) return;
    const size_t akhir = std::min(isi.find('\n', kunci), isi.size());
    const std::string baris = isi.substr(kunci, akhir - kunci), baru = std::string(kAgresif, sizeof kAgresif - 1 - sizeof "false");
    const size_t sama = baris.find('=');
    std::string nilai = sama == std::string::npos ? " false" : baris.substr(sama + 1);
    if (const size_t t = nilai.find("true"); t != std::string::npos) nilai.replace(t, 4, "aggressive");
    while (!nilai.empty() && nilai[0] == ' ') nilai.erase(0, 1);
    isi.replace(awal, akhir - awal, baru + nilai);
}
// regen_cooldown disisipkan tepat di bawah regen yang lain
static void jeda_baru(std::string &isi) {
    static const char lama[] = "yang diisi tiap 1 detik";
    if (const size_t t = isi.find(lama); t != std::string::npos) isi.replace(t, sizeof lama - 1, "yang diisi tiap regen_cooldown");
    if (isi.find("\nregen_cooldown") != std::string::npos) return;
    const size_t k = isi.find("\nregen_rage");
    if (k == std::string::npos) return;
    const size_t akhir = isi.find('\n', k + 1);
    if (akhir == std::string::npos) isi += std::string("\n") + kJeda;
    else isi.insert(akhir + 1, kJeda);
}
static void perbarui(const std::string &path) {
    std::string isi;
    if (FILE *f = fopen(path.c_str(), "r")) {
        char b[512];
        for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) isi.append(b, n);
        fclose(f);
    }
    const std::string semula = isi;
    agresif_baru(isi);
    jeda_baru(isi);
    if (isi == semula) return;
    if (FILE *f = fopen((path + ".baru").c_str(), "w")) {
        const bool utuh = fwrite(isi.data(), 1, isi.size(), f) == isi.size();
        if (!fclose(f) && utuh) { remove(path.c_str()); rename((path + ".baru").c_str(), path.c_str()); }
    }
}

static Config muat() {
    Config c;
    const std::string path = bas_path("config.ini");
    perbarui(path);
    if (FILE *f = fopen(path.c_str(), "r")) {
        char b[256], k[64], v[64];
        bool ada = false, agresif = false, gold = false, kamera = false, cooldown = false;
        while (fgets(b, sizeof b, f)) {
            if (char *p = strchr(b, '#')) *p = 0;
            if (sscanf(b, " %63[a-z_] = %63s", k, v) != 2) continue;
            if (!strcmp(k, "resolution")) c.resolusi = std::clamp(atoi(v), 0, 3);
            else if (!strcmp(k, "profil")) c.profil = ya(v);
            else if (!strcmp(k, "regen_health")) { c.regen_health = persen(v); ada = true; }
            else if (!strcmp(k, "regen_musou")) c.regen_musou = persen(v);
            else if (!strcmp(k, "regen_rage")) c.regen_rage = persen(v);
            else if (!strcmp(k, "regen_cooldown")) { c.regen_cooldown = jeda(v); cooldown = true; }
            else if (!strcmp(k, "gold")) { c.gold = int(std::clamp(atof(v), 0.0, 9999999.0)); gold = true; }   // "false" = 0
            else if (!strcmp(k, "aggressive_enemy")) { c.aggressive_enemy = !strcmp(v, "extreme") ? 2 : ya(v) || !strcmp(v, "aggressive"); agresif = true; }   // true = nilai versi lama
            else if (!strcmp(k, "camera_distance")) {
                char *akhir;
                const double n = strtod(v, &akhir);
                c.camera_distance = akhir == v ? 0 : int(std::clamp(n, double(kKameraMin), double(kKameraMaks)));   // bukan angka = mati
                kamera = true;
            }
            else if (!strcmp(k, "unlock_all_equipment")) c.unlock_equipment = ya(v);
            else if (!strcmp(k, "unlock_all_stage")) c.unlock_stage = ya(v);
            else if (!strcmp(k, "unlock_all_costume")) c.unlock_costume = ya(v);
            else if (!strcmp(k, "all_character_max")) c.character_max = ya(v);
            else if (!strcmp(k, "all_weapon_max")) c.weapon_max = ya(v);
        }
        fclose(f);
        if (!gold && (f = fopen(path.c_str(), "a"))) { fprintf(f, ada ? "\n%s" : "\n[cheat]\n%s", kGold); fclose(f); }
        if (!ada && (f = fopen(path.c_str(), "a"))) { fputs(kCheat, f); fputs(kJeda, f); fclose(f); }   // config.ini versi lama
        if (ada && !cooldown && (f = fopen(path.c_str(), "a"))) { fprintf(f, "\n%s", kJeda); fclose(f); }
        if (!agresif && (f = fopen(path.c_str(), "a"))) { fprintf(f, "\n%s", kAgresif); fclose(f); }
        if (!kamera && (f = fopen(path.c_str(), "a"))) { fprintf(f, "\n%s", kKamera); fclose(f); }
    } else if ((f = fopen(path.c_str(), "w"))) {
        fprintf(f, "[video]\n# 1 = asli Wii (paling ringan), 2 = 2x (bawaan), 3 = 3x, 0 = ikut layar (2 handheld, 3 dock)\nresolution = %d\n", c.resolusi);
        fputs(kCheat, f);
        fputs(kJeda, f);
        fputs(kAgresif, f);
        fputs(kKamera, f);
        fputs(kGold, f);
        fclose(f);
    }
    host_log("[config] regen health=%g musou=%g rage=%g cooldown=%g detik gold=%d kamera=%d musuh agresif=%d unlock equipment=%d stage=%d costume=%d max karakter=%d senjata=%d", c.regen_health,
             c.regen_musou, c.regen_rage, c.regen_cooldown, c.gold, c.camera_distance, c.aggressive_enemy, c.unlock_equipment, c.unlock_stage, c.unlock_costume, c.character_max, c.weapon_max);
    host_log("[config] resolution=%d profil=%d", c.resolusi, c.profil);
    return c;
}
const Config &config() {
    static const Config c = muat();
    return c;
}
