// Tiga putaran terpanas thread gambar saat bertempur: menyusun matriks tulang (80165844) lalu memindahkan titik
// (801657C4) dan normal (8016574C) tiap karakter. Kode asli memakai paired single dua angka sekaligus dan menukar
// urutan byte tiap angka; di sini empat angka sekaligus. Hitungan dan urutannya sama dengan kode asli.
// Bila alamatnya tidak biasa, fungsi aslinya yang dipakai. Disertakan dari guest.cpp (clang).
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif
namespace {
typedef float v4 __attribute__((vector_size(16)));
typedef uint8_t v16b __attribute__((vector_size(16)));
inline v4 be4(const uint8_t *p) {
    v16b b; __builtin_memcpy(&b, p, 16);
    return (v4)__builtin_shufflevector(b, b, 3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12);
}
inline void tulis4(uint8_t *p, v4 v, size_t n) {
    v16b b = (v16b)v;
    b = __builtin_shufflevector(b, b, 3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12);
    __builtin_memcpy(p, &b, n);
}
#ifdef __ARM_NEON   // intrinsik NEON: __builtin_elementwise_fma baru ada di clang 17
inline v4 kali_tambah(v4 a, v4 b, v4 c) { return (v4)vfmaq_f32((float32x4_t)c, (float32x4_t)a, (float32x4_t)b); }
inline v4 batasi(v4 v, v4 lo, v4 hi) { return (v4)vminq_f32(vmaxq_f32((float32x4_t)v, (float32x4_t)lo), (float32x4_t)hi); }
#else
inline v4 kali_tambah(v4 a, v4 b, v4 c) { for (int i = 0; i < 4; i++) a[i] = __builtin_fmaf(a[i], b[i], c[i]); return a; }
inline v4 batasi(v4 v, v4 lo, v4 hi) { for (int i = 0; i < 4; i++) v[i] = v[i] < lo[i] ? lo[i] : v[i] > hi[i] ? hi[i] : v[i]; return v; }
#endif
inline v4 rata(float f) { return v4{f, f, f, f}; }
inline uint8_t *rw(uint32_t a, uint32_t n) { return const_cast<uint8_t *>(guest_ptr(a, n)); }
struct Tulang { v4 c0, c1, c2, t; };
inline Tulang tulang(const uint8_t *m) {
    const v4 a = be4(m), b = be4(m + 12), c = be4(m + 24), d = be4(m + 32);
    return {a, b, c, __builtin_shufflevector(d, d, 1, 2, 3, 3)};
}
constexpr uint32_t MATRIKS_MAKS = 0x4000;

// r3 = titik (x, y, z, nomor matriks), r4 = matriks 48 byte, r5 = keluaran, r6 = jumlah; nomor -1 = matriks sebelumnya
bool kulit_titik(CpuContext *c) {
    const uint32_t n = c->gpr[6];
    if (!n || n > 0x10000 || (c->gqr[0] & 0x00070007)) return false;
    const uint8_t *s = guest_ptr(c->gpr[3], n * 16);
    uint8_t *o = rw(c->gpr[5], n * 12);
    if (!s || !o) return false;
    Tulang m{};
    bool ada = false;
    for (uint32_t i = 0; i < n; i++, s += 16, o += 12) {
        const uint32_t k = be32(s + 12);
        if (k != 0xFFFFFFFFu) {
            const uint8_t *p = k < MATRIKS_MAKS ? guest_ptr(c->gpr[4] + k * 48, 48) : nullptr;
            if (!p) return false;
            m = tulang(p); ada = true;
        }
        if (!ada) return false;
        const v4 v = be4(s);
        tulis4(o, kali_tambah(m.c2, rata(v[2]), kali_tambah(m.c1, rata(v[1]), kali_tambah(m.c0, rata(v[0]), m.t))), 12);
    }
    return true;
}
// normal s16 x3 + nomor u16. Kode asli mengalikan baris pertama per komponen (ps_mul), bukan dengan x saja: ditiru
bool kulit_normal(CpuContext *c) {
    const uint32_t n = c->gpr[6], q = c->gqr[6];
    if (!n || n > 0x10000 || (c->gqr[0] & 0x00070000) || (q & 7) != 7 || (q >> 16 & 7) != 7) return false;
    const uint8_t *s = guest_ptr(c->gpr[3], n * 8);
    uint8_t *o = rw(c->gpr[5], n * 6);
    if (!s || !o) return false;
    auto skala = [](uint32_t v) { int k = v & 63; return k > 31 ? k - 64 : k; };
    const v4 masuk = rata(__builtin_ldexpf(1.0f, -skala(q >> 24))), keluar = rata(__builtin_ldexpf(1.0f, skala(q >> 8)));
    const v4 lo = rata(-32768.0f), hi = rata(32767.0f);
    Tulang m{};
    bool ada = false;
    auto s16 = [](const uint8_t *p) { return float(int16_t(p[0] << 8 | p[1])); };
    for (uint32_t i = 0; i < n; i++, s += 8, o += 6) {
        const uint32_t k = s[6] << 8 | s[7];
        if (k != 0xFFFFu) {
            const uint8_t *p = k < MATRIKS_MAKS ? guest_ptr(c->gpr[4] + k * 48, 48) : nullptr;
            if (!p) return false;
            m = tulang(p); ada = true;
        }
        if (!ada) return false;
        const v4 v = v4{s16(s), s16(s + 2), s16(s + 4), 0} * masuk;
        const v4 pertama = v4{v[0], v[1], v[0], 0};
        v4 r = kali_tambah(m.c2, rata(v[2]), kali_tambah(m.c1, rata(v[1]), m.c0 * pertama)) * keluar;
        r = batasi(r, lo, hi);
        for (int j = 0; j < 3; j++) { const int16_t x = int16_t(r[j]); o[j * 2] = uint8_t(x >> 8); o[j * 2 + 1] = uint8_t(x); }
    }
    return true;
}
// r4 = daftar campuran (3 nomor, jumlah, 3 bobot u16), r5 = jumlah; sumber di locked cache (80 byte per tulang)
bool kulit_matriks(CpuContext *c) {
    const uint32_t n = c->gpr[5], sda = c->gpr[13], ke = MemoryInline::Read32Slow(sda - 21856), q = c->gqr[3] >> 16;
    if (!n || n > 0x4000 || (c->gqr[0] & 0x00070007) || (q & 7) != 5) return false;
    const uint8_t *s = guest_ptr(c->gpr[4], n * 16);
    uint8_t *o = rw(ke, n * 48);
    if (!s || !o) return false;
    int sk = q >> 8 & 63; if (sk > 31) sk -= 64;
    const float bagi = MemoryInline::ReadFloat32Slow(c->gpr[2] - 24944), satu = __builtin_ldexpf(1.0f, -sk);
    for (uint32_t i = 0; i < n; i++, s += 16, o += 48) {
        const uint32_t jumlah = s[6] << 8 | s[7];
        if (jumlah > 3) return false;
        v4 a{}, b{}, d{};
        for (uint32_t j = 0; j < jumlah; j++) {
            const uint32_t k = s[j * 2] << 8 | s[j * 2 + 1];
            const uint8_t *p = guest_ptr(0xE0000000u + k * 80, 48);
            if (!p) return false;
            const v4 w = rata(float(s[8 + j * 2] << 8 | s[9 + j * 2]) * satu * bagi);
            a = kali_tambah(be4(p), w, a); b = kali_tambah(be4(p + 16), w, b); d = kali_tambah(be4(p + 32), w, d);
        }
        // baris 3x4 menjadi kolom 4x3
        tulis4(o, v4{a[0], b[0], d[0], a[1]}, 16);
        tulis4(o + 16, v4{b[1], d[1], a[2], b[2]}, 16);
        tulis4(o + 32, v4{d[2], a[3], b[3], d[3]}, 16);
    }
    MemoryInline::Write32Slow(sda - 21852, ke);
    return true;
}
}  // namespace

#ifndef __SWITCH__   // SIM_CEK=1: kode asli dijalankan juga, hasilnya dibandingkan
static void kulit_cek(const char *nama, CpuContext *c, bool (*f)(CpuContext *), void (*asli)(CpuContext *), uint32_t ke, uint32_t n, int lebar) {
    static const bool cek = getenv("SIM_CEK");
    if (!cek) { if (!f(c)) asli(c); return; }
    const CpuContext awal = *c;
    asli(c);
    const CpuContext akhir = *c;
    std::vector<uint8_t> a(guest_ptr(ke, n), guest_ptr(ke, n) + n);
    *c = awal;
    struct Hit { uint64_t kali, tolak, angka, beda; double maks; };
    static std::map<std::string, Hit> hit;
    Hit &h = hit[nama];
    h.kali++;
    if (!f(c)) h.tolak++;
    const uint8_t *b = guest_ptr(ke, n);
    for (uint32_t i = 0; i + lebar <= n; i += lebar) {
        double x, y;
        if (lebar == 4) { float p, q; uint32_t u = be32(&a[i]), v = be32(b + i); memcpy(&p, &u, 4); memcpy(&q, &v, 4); x = p; y = q; }
        else { x = int16_t(a[i] << 8 | a[i + 1]); y = int16_t(b[i] << 8 | b[i + 1]); }
        h.angka++;
        const double d = std::abs(x - y) / (lebar == 4 ? std::max(1.0, std::abs(x)) : 1.0);
        if (d > 0) h.beda++;
        if (!(d <= h.maks)) h.maks = d;
    }
    if (h.kali % 20000 == 1) host_log("[cek] %s: %llu panggilan, %llu ditolak, %llu angka, %llu beda, selisih terbesar %g", nama, (unsigned long long)h.kali,
                                     (unsigned long long)h.tolak, (unsigned long long)h.angka, (unsigned long long)h.beda, h.maks);
    *c = akhir;
}
#define KULIT(nama, f, asli, ke, n, lebar) kulit_cek(nama, c, f, asli, ke, n, lebar)
#else
#define KULIT(nama, f, asli, ke, n, lebar) do { if (!f(c)) asli(c); } while (0)
#endif
