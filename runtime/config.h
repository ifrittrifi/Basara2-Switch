// Setelan pemain: config.ini di folder NRO, dibuat otomatis bila belum ada.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string>

#ifdef __SWITCH__
#define BAS_DIR "sdmc:/switch/Basara2-Switch"
#else
#define BAS_DIR (getenv("SIM_DIR") ? getenv("SIM_DIR") : ".")
#endif
inline std::string bas_path(const char *nama) { return std::string(BAS_DIR) + "/" + nama; }

struct Config {
    int resolusi = 2;               // 0 = ikut layar, 1 = 640x528, 2 = 2x, 3 = 3x
    bool profil = false;
    // cheat: persen dari nilai maksimum yang diisi tiap regen_cooldown, 0 = mati
    double regen_health = 0, regen_musou = 0, regen_rage = 0;
    double regen_cooldown = 0.1;     // detik, berlaku untuk semua regen; "false" = 0,1
    int gold = 0;                    // 0 = mati
    int camera_distance = 0;                // 0 = mati (jarak asli)
    int aggressive_enemy = 0;               // 0 = mati, 1 = aggressive, 2 = extreme
    bool unlock_equipment = false, unlock_stage = false, unlock_costume = false, character_max = false, weapon_max = false;
};
const Config &config();             // dibaca sekali
