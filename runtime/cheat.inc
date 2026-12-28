// Cheat dari config.ini. Disertakan dari hooks.inc.
//
// Regen: dijalankan setelah 8021F384, fungsi per frame karakter pemain (tidak jalan saat jeda); 60 frame = 1 detik, diisi tiap regen_cooldown.
//   karakter: +0x500 nyawa, +0x56C nyawa maks, +0x98C/+0x994 meter basara kini/maks, +0xA09/+0xA0A stok Hero Time kini/maks.
//   Meter yang penuh diserahkan ke fungsi game (80247824, 8022FE48) agar efek dan aturannya tetap asli.
// Unlock/max: ditulis ke data save di memori setelah save baru dibuat (8002F33C), save game pertama diimpor (80030310),
//   atau save dimuat (80155C84). Nilai hanya dinaikkan (kecuali gold). Tidak mengubah berkas save sampai pemain menyimpan sendiri.
extern "C" void func_80247824(CpuContext *);
extern "C" void func_8022FE48(CpuContext *);
namespace {
uint8_t c8(uint32_t a) { return MemoryInline::Read8Slow(a); }
uint32_t c32(uint32_t a) { return MemoryInline::Read32Slow(a); }
void t8(uint32_t a, uint8_t v) { MemoryInline::Write8Slow(a, v); }
void t32(uint32_t a, uint32_t v) { MemoryInline::Write32Slow(a, v); }
// bit 0x80 = tanda "baru" di menu, dibiarkan
void naik8(uint32_t a, uint8_t v) { const uint8_t k = c8(a); if ((k & 0x7F) < v) t8(a, (k & 0x80) | v); }

struct Regen { uint32_t aktor; int frame; double nyawa, musou, rage; } g_regen[2];

void cheat_regen(CpuContext *c, uint32_t p) {
    const Config &s = config();
    if (s.regen_health <= 0 && s.regen_musou <= 0 && s.regen_rage <= 0) return;
    const uint32_t ke = c8(p + 2184), bendera = c32(p + 1272);
    if (ke > 1 || (bendera & 0x000C0000)) return;                          // hanya pemain, bukan karakter komputer (8012C530)
    Regen &r = g_regen[ke];
    if (r.aktor != p) r = {p, 0, 0, 0, 0};
    if (++r.frame < std::max(1, int(s.regen_cooldown * 60 + 0.5))) return;
    r.frame = 0;
    const int nyawa = int(c32(p + 1280));
    if (nyawa <= 0 || (bendera & 0x100) || (c32(p + 1948) & 0x20000000) || c8(p + 1261) == 47) return;   // mati (802303B0)
    if (s.regen_health > 0) {
        const int maks = int(c32(p + 1388));
        if (nyawa < maks) {
            r.nyawa += maks * s.regen_health / 100;
            const int n = int(r.nyawa); r.nyawa -= n;
            t32(p + 1280, uint32_t(std::min(maks, nyawa + n)));
        } else r.nyawa = 0;
    }
    // saat jurus basara berjalan game sendiri tidak menambah meternya (8022D4D8)
    if (s.regen_musou > 0 && !((c32(p + 1940) | c32(p + 1948)) & 0x1000)) {
        const int kini = int(c32(p + 2444)), maks = int(c32(p + 2452));
        if (kini < maks || c32(p + 2460) < c32(p + 2456)) {
            r.musou += maks * s.regen_musou / 100;
            const int n = int(r.musou); r.musou -= n;
            if (kini + n < maks) t32(p + 2444, uint32_t(kini + n));
            else { c->gpr[3] = p; c->gpr[4] = uint32_t(n); func_80247824(c); }
        } else r.musou = 0;
    }
    if (s.regen_rage > 0) {
        const int kini = c8(p + 2569), maks = c8(p + 2570);
        if (kini < maks) {
            r.rage += maks * s.regen_rage / 100;
            const int n = int(r.rage + 1e-9);
            if (n > 0) { r.rage -= n; c->gpr[3] = p; c->gpr[4] = uint32_t(std::min(n, maks - kini)); func_8022FE48(c); }
        } else r.rage = 0;
    }
}

constexpr uint32_t kKarakter = 0x80530928, kUkuran = 5512, kUmum = 0x80558F18;   // 80155BE0, 80155C24
// Level jurus khusus tiap karakter pada level 99, dari tabel level game (80240AD4, aturan 80283A18)
const uint8_t kJurus[30][8] = {
    {3, 1, 1, 1, 3, 3, 0, 0},    {3, 1, 3, 1, 1, 3, 1, 0},
    {3, 1, 3, 3, 3, 3, 3, 0},    {1, 1, 3, 1, 1, 1, 3, 0},
    {1, 1, 3, 1, 1, 1, 3, 0},    {3, 3, 1, 1, 1, 3, 0, 0},
    {3, 3, 1, 3, 3, 3, 0, 0},    {1, 3, 1, 1, 3, 3, 3, 0},
    {1, 1, 1, 1, 1, 3, 3, 0},    {1, 1, 1, 1, 1, 1, 3, 0},
    {1, 3, 1, 1, 1, 3, 1, 0},    {1, 1, 3, 3, 1, 1, 3, 0},
    {1, 1, 1, 3, 3, 1, 0, 0},    {3, 1, 1, 1, 1, 1, 0, 0},
    {3, 3, 3, 3, 3, 3, 3, 0},    {1, 1, 3, 1, 1, 3, 3, 0},
    {3, 0, 3, 0, 0, 0, 0, 0},    {1, 3, 1, 3, 3, 3, 0, 0},
    {0, 3, 1, 0, 0, 0, 0, 0},    {1, 3, 1, 1, 3, 3, 1, 0},
    {3, 3, 0, 0, 0, 0, 0, 0},    {3, 3, 3, 1, 1, 3, 1, 0},
    {1, 3, 3, 1, 3, 1, 3, 0},    {1, 3, 3, 3, 1, 1, 0, 0},
    {3, 3, 0, 0, 0, 0, 0, 0},    {3, 3, 1, 3, 1, 3, 1, 0},
    {3, 1, 3, 1, 3, 1, 0, 0},    {1, 3, 1, 3, 1, 1, 0, 0},
    {0, 1, 3, 0, 0, 0, 0, 0},    {3, 1, 3, 3, 3, 0, 0, 0},
};
void cheat_data() {
    const Config &s = config();
    for (uint32_t i = 0; i < 30; i++) {
        const uint32_t p = kKarakter + i * kUkuran;
        if (s.character_max) {
            naik8(p + 12, 99);                                             // level
            if (c32(p) < 1000000) t32(p, 1000000);                         // EXP untuk level itu
            for (int j = 0; j < 3; j++) naik8(p + 16 + j, 10);             // peningkatan di toko
            naik8(p + 29, 3);
            for (int j = 0; j < 8; j++) naik8(p + 32 + j, kJurus[i][j]);
            naik8(p + 56, 5);                                              // slot perlengkapan
        }
        if (s.unlock_equipment || s.weapon_max) {                          // 8 senjata dan 3 pelindung, level 1-100
            const uint8_t v = s.weapon_max ? 100 : 1;
            for (int j = 0; j < 8; j++) naik8(p + 40 + j, v);
            for (int j = 1; j < 4; j++) naik8(p + 48 + j, v);
        }
        if (s.unlock_costume) { naik8(p + 60, 1); naik8(p + 61, 1); }
    }
    if (s.gold > 0) t32(kUmum + 24, uint32_t(s.gold));                     // batas game 9999999 (80280B74)
    if (s.unlock_equipment) {
        for (int i = 0; i < 183; i++) {
            if (i == 0 || i == 19 || (i >= 32 && i <= 49) || i == 74 || i == 135 || i == 149) continue;   // nomor kosong
            naik8(kUmum + 56 + i, i >= 50 && i <= 54 ? 100 : 1);           // 50-54 = barang habis pakai
        }
        t32(kUmum + 40, 0xFFFFFFFF);                                       // barang dagangan toko
        t32(kUmum + 44, c32(kUmum + 44) | 0x7F);
    }
    if (s.unlock_stage) {                                                  // 80140CD4: stage 0-48 lalu 49-78
        t32(kUmum, 0xFFFFFFFF); t32(kUmum + 4, 0xFFFFFFFF);
        t32(kUmum + 328, c32(kUmum + 328) | 0x2407FFFF);
    }
}

// ---- Jarak kamera ----
// 8005303C menempatkan kamera permainan di belakang karakter: +0xC38 jarak (menuju +0x124, aslinya 42), +0x138 tinggi kamera, +0x130
// tinggi titik yang disorot, lalu memeriksa dinding di antaranya. Selama fungsi itu berjalan jarak dan selisih tingginya dikali,
// jadi sudut pandangnya tetap. Kamera adegan cerita tidak lewat sini.
struct JarakKamera {
    const uint32_t p;
    uint32_t jarak = 0, tinggi = 0;
    explicit JarakKamera(uint32_t kamera) : p(config().camera_distance ? kamera : 0) {
        if (!p) return;
        const float kali = config().camera_distance / 42.0f, sorot = MemoryInline::ReadFloat32Slow(p + 0x130);
        jarak = c32(p + 0xC38); tinggi = c32(p + 0x138);
        MemoryInline::WriteFloat32Slow(p + 0xC38, MemoryInline::ReadFloat32Slow(p + 0xC38) * kali);
        MemoryInline::WriteFloat32Slow(p + 0x138, sorot + (MemoryInline::ReadFloat32Slow(p + 0x138) - sorot) * kali);
    }
    ~JarakKamera() { if (p) { t32(p + 0xC38, jarak); t32(p + 0x138, tinggi); } }
};

// ---- Musuh agresif ----
uint32_t g_detak;                              // naik tiap frame permainan (8010CDC8)
// 8010CDC8 menghitung tiap frame seberapa berani prajurit musuh menyerang (di game asli naik sendiri bila pemain lama bertahan):
//   8051B9BE tambahan peluang mendekat (dari 10), 8051B9C4 sudut serang di sekitar pemain (radian),
//   8051BE25 tambahan jatah penyerang serentak, 8051BE2E jeda antarserangan (frame).
// Dipakai angka yang sama dengan tahap 7200 frame milik game. Terukur di stage 2, pemain diam 32 detik: damage 4716 -> 16244.
// Mode extreme memakai jarak milik game sendiri, dari tabel tiap jenis prajurit (+0x620, dipasang 800EA3B8):
//   +16 jarak menyerang (15-300), +20 jarak kejar (150-500; di luar itu prajurit berhenti mengepung).
void cheat_agresif() {
    g_detak++;
    if (!config().aggressive_enemy) return;
    if (c8(0x8051B9BE) < 16) t8(0x8051B9BE, 16);
    t8(0x8051BE25, uint8_t(std::min(c8(0x8051BE25) + 6, 40)));
    const uint8_t jeda = config().aggressive_enemy == 2 ? 1 : 10;
    if (c8(0x8051BE2E) > jeda) t8(0x8051BE2E, jeda);
    if (MemoryInline::ReadFloat32Slow(0x8051B9C4) < 3.1415927f) MemoryInline::WriteFloat32Slow(0x8051B9C4, 3.1415927f);
}
// Mode extreme: prajurit musuh yang pemainnya sudah di dalam jarak kejar. Syarat "sudah melihat pemain" (+0x77C bit 0) tetap
// milik game; yang sedang diperintah misi menuju atau menjaga satu tempat (+0x77C bit 16) dibiarkan.
struct Pemain { uint32_t aktor, detak; } g_pemain[2];
bool mengejar(uint32_t p) {
    if (config().aggressive_enemy != 2 || (c8(p + 1288) & 1)) return false;   // 1 dan 3 = pihak pemain
    const uint32_t tabel = c32(p + 1568);
    if (!tabel || !(c32(p + 472) & 4) || (c32(p + 1916) & 0x10001) != 1) return false;
    const float jarak = MemoryInline::ReadFloat32Slow(tabel + 20);
    for (const Pemain &o : g_pemain) {
        if (!o.aktor || g_detak - o.detak > 3) continue;
        const float x = MemoryInline::ReadFloat32Slow(p + 4) - MemoryInline::ReadFloat32Slow(o.aktor + 4);
        const float z = MemoryInline::ReadFloat32Slow(p + 12) - MemoryInline::ReadFloat32Slow(o.aktor + 12);
        if (x * x + z * z < jarak * jarak) return true;
    }
    return false;
}
void cheat_pemain(uint32_t p) {
    const uint32_t ke = c8(p + 2184);
    if (ke < 2 && !(c32(p + 1272) & 0x000C0000)) g_pemain[ke] = {p, g_detak};   // bukan karakter komputer (8012C530)
}
// Pembatas milik game yang dibuka untuk mereka:
//   +0x644 bit 1 giliran maju (jatah 8051BE25), bit 3 hanya 8 prajurit pertama yang mengutamakan pemain (8011B010)
//   8051BE2F larangan menyerang selama satu prajurit lain sedang menyerang (800EA28C)
//   80130758 anggota regu menunggu pemimpinnya bergerak dulu, 801762C4 menunggu teman yang berdiri di depannya
// Jeda 2-5 detik sesudah menyerang (+0x518, dikurangi tiap frame di 8012C934) menjadi 1 detik sejak serangannya selesai.
void cheat_prajurit(uint32_t p) {
    if (!mengejar(p)) return;
    t8(p + 1605, c8(p + 1605) | 10);
    t32(p + 1572, c32(c32(p + 1568) + 16));
    const int jeda = int16_t(c8(p + 1304) << 8 | c8(p + 1305));
    if (jeda > 60 || (c32(p + 1920) & 16)) { t8(p + 1304, 0); t8(p + 1305, 60); }   // +0x780 bit 4 = sedang menyerang
    t8(0x8051BE2F, 0);
}
// Jenderal musuh: sesudah satu rangkaian serangan selesai, naskahnya menunggu +8 frame (80138908). Aslinya
// umumnya di bawah 1 detik; yang lebih lama dipotong menjadi 1 detik.
void cheat_jenderal(uint32_t p) {
    if (config().aggressive_enemy != 2 || (c8(p + 1288) & 1) || !(c32(p + 1916) & 1)) return;
    const uint32_t naskah = c32(p + 1800);
    if (naskah && (c8(naskah + 8) << 8 | c8(naskah + 9)) > 60) { t8(naskah + 8, 0); t8(naskah + 9, 60); }
}
// AI jenderal musuh (+0x508 = 0 atau 2) membaca tingkat kesulitan untuk peluang balasan, kecepatan serangan, jurus basara, dan
// Hero Time. Selama fungsi AI itu berjalan, tingkat kesulitan dilaporkan Ultimate; hitungan nyawa dan damage tidak ikut.
int g_aiJenderal;
struct AiJenderal {
    const bool ya;
    explicit AiJenderal(uint32_t p) : ya(config().aggressive_enemy && !(c8(p + 1288) & 1)) { g_aiJenderal += ya; }
    ~AiJenderal() { g_aiJenderal -= ya; }
};
}  // namespace
