// Membaca config.ini di folder NRO; dibuat otomatis bila belum ada.
#include "config.h"
#include "host.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>

static const char kGold[] = "# gold: isi nominal 1 - 9999999, dipasang tiap game dibuka atau save dimuat; false = mati\ngold = false\n";
static const char kCheat[] =
    "\n[cheat]\n"
    "# regen: persen dari nilai maksimum yang diisi tiap 1 detik, misalnya 10 = 10%; false = mati\n"
    "# regen_rage = stok Hero Time (lingkaran di kiri wajah)\n"
    "regen_health = false\nregen_musou = false\nregen_rage = false\n"
    "# musuh dan bos lebih sering menyerang (true / false). Nyawa dan damage musuh tidak berubah\n"
    "aggressive_enemy = false\n"
    "# true / false. Menjadi permanen bila game disimpan\n"
    "unlock_all_equipment = false\nunlock_all_stage = false\nunlock_all_costume = false\n"
    "all_character_max = false\nall_weapon_max = false\n";

static bool ya(const char *v) { return !strcmp(v, "1") || !strcmp(v, "true"); }
static double persen(const char *v) { return std::clamp(atof(v), 0.0, 100.0); }   // "false" = 0

static Config muat() {
    Config c;
    const std::string path = bas_path("config.ini");
    if (FILE *f = fopen(path.c_str(), "r")) {
        char b[256], k[64], v[64];
        bool ada = false, agresif = false, gold = false;
        while (fgets(b, sizeof b, f)) {
            if (char *p = strchr(b, '#')) *p = 0;
            if (sscanf(b, " %63[a-z_] = %63s", k, v) != 2) continue;
            if (!strcmp(k, "resolution")) c.resolusi = std::clamp(atoi(v), 0, 3);
            else if (!strcmp(k, "profil")) c.profil = ya(v);
            else if (!strcmp(k, "regen_health")) { c.regen_health = persen(v); ada = true; }
            else if (!strcmp(k, "regen_musou")) c.regen_musou = persen(v);
            else if (!strcmp(k, "regen_rage")) c.regen_rage = persen(v);
            else if (!strcmp(k, "gold")) { c.gold = int(std::clamp(atof(v), 0.0, 9999999.0)); gold = true; }   // "false" = 0
            else if (!strcmp(k, "aggressive_enemy")) { c.aggressive_enemy = ya(v); agresif = true; }
            else if (!strcmp(k, "unlock_all_equipment")) c.unlock_equipment = ya(v);
            else if (!strcmp(k, "unlock_all_stage")) c.unlock_stage = ya(v);
            else if (!strcmp(k, "unlock_all_costume")) c.unlock_costume = ya(v);
            else if (!strcmp(k, "all_character_max")) c.character_max = ya(v);
            else if (!strcmp(k, "all_weapon_max")) c.weapon_max = ya(v);
        }
        fclose(f);
        if (!gold && (f = fopen(path.c_str(), "a"))) { fprintf(f, ada ? "\n%s" : "\n[cheat]\n%s", kGold); fclose(f); }
        if (!ada && (f = fopen(path.c_str(), "a"))) { fputs(kCheat, f); fclose(f); }   // config.ini versi lama
        else if (!agresif && (f = fopen(path.c_str(), "a"))) {
            fputs("\n# musuh dan bos lebih sering menyerang (true / false). Nyawa dan damage musuh tidak berubah\naggressive_enemy = false\n", f);
            fclose(f);
        }
    } else if ((f = fopen(path.c_str(), "w"))) {
        fprintf(f, "[video]\n# 1 = asli Wii (paling ringan), 2 = 2x (bawaan), 3 = 3x, 0 = ikut layar (2 handheld, 3 dock)\nresolution = %d\n", c.resolusi);
        fputs(kCheat, f);
        fputs(kGold, f);
        fclose(f);
    }
    host_log("[config] regen health=%g musou=%g rage=%g gold=%d musuh agresif=%d unlock equipment=%d stage=%d costume=%d max karakter=%d senjata=%d", c.regen_health,
             c.regen_musou, c.regen_rage, c.gold, c.aggressive_enemy, c.unlock_equipment, c.unlock_stage, c.unlock_costume, c.character_max, c.weapon_max);
    host_log("[config] resolution=%d profil=%d", c.resolusi, c.profil);
    return c;
}
const Config &config() {
    static const Config c = muat();
    return c;
}
