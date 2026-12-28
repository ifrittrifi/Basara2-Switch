// Pembuka kompresi berkas game (803543B0: kamus per huruf + penyandi rentang), ditulis ulang untuk CPU host. Versi terjemahannya
// memakan lebih dari 80% waktu CPU saat memuat dan berjalan ratusan milidetik tanpa pernah menyalakan interupsi, sehingga
// cadangan suara habis (suara pecah saat persiapan pertempuran). Di sini interupsi diberi giliran tiap beberapa ribu simbol.
// Hasilnya sama byte per byte dengan aslinya (diuji di simulasi). Disertakan dari guest.cpp.
#include <cstdlib>
namespace {
constexpr uint32_t kMasukan = 0x80590140;   // penunjuk data terkompresi berikutnya
struct Rentang { uint32_t lebar, kode; const uint8_t *in; };
struct ModelK {
    uint32_t total, geser, batas, n;
    bool siap;
    uint16_t frek[2048], lebar[2048], awal[2048];
    uint16_t cari[65536];
    bool muat(uint32_t p) {
        auto r = [p](uint32_t o) { return MemoryInline::Read32Slow(p + o); };
        total = r(8); geser = r(12); batas = r(16); n = r(24);
        siap = false;
        const uint8_t *f = n && n <= 2048 ? guest_ptr(r(4), n * 2) : nullptr, *k = f ? guest_ptr(r(20), n * 4) : nullptr;
        if (!k) return false;
        for (uint32_t i = 0; i < n; i++) { frek[i] = f[i * 2] << 8 | f[i * 2 + 1]; lebar[i] = k[i * 4] << 8 | k[i * 4 + 1]; awal[i] = k[i * 4 + 2] << 8 | k[i * 4 + 3]; }
        // sebelum total pertama tercapai tabel pencarian bisa sudah diisi pemanggil; isinya selalu turunan dari kedua tabel di atas
        return true;
    }
    uint32_t baca(Rentang &z) {
        if (z.lebar <= 0x800000u) {
            const int k = z.lebar > 0x8000u ? 1 : z.lebar > 0x80u ? 2 : 3;
            for (int i = 0; i < k; i++) { z.kode = z.kode << 8 | *z.in++; z.lebar <<= 8; }
        }
        z.lebar >>= 14;
        const uint32_t v = z.lebar ? (z.kode / z.lebar) & 0xFFFF : 0;
        if (!siap) {
            uint32_t pos = 0;
            for (uint32_t i = 0; i < n; i++) for (const uint32_t akhir = uint32_t(lebar[i]) + awal[i]; pos < akhir && pos < 65536; pos++) cari[pos] = uint16_t(i);
            siap = true;
        }
        const uint32_t s = cari[v] < n ? cari[v] : 0;
        z.kode -= z.lebar * awal[s];
        z.lebar = (z.lebar * lebar[s]) >> 1;
        frek[s]++;
        total++;
        if (int32_t(geser) < 15) {
            if (total == batas) {
                const uint32_t m = (1u << (15 - geser)) & 0xFFFF;
                uint32_t a = 0;
                for (uint32_t i = 0; i < n; i++) { awal[i] = uint16_t(a); lebar[i] = uint16_t(m * frek[i]); a += lebar[i]; }
                siap = false;
                batas = 1u << ++geser;
            }
        } else if (total >= 32768) {
            uint32_t a = 0, t = 0;
            for (uint32_t i = 0; i < n; i++) { const uint16_t f = frek[i]; lebar[i] = f; awal[i] = uint16_t(a); a += f; if (f >= 2) frek[i] = f >> 1; t += frek[i]; }
            siap = false;
            total = t;
        }
        return s;
    }
};
struct Kerja { ModelK huruf, panjang; struct { uint32_t i, letak[512], panjang[512]; } kamus[256]; };
}

static bool kompres_buka(CpuContext *c, uint32_t s, uint32_t tujuan, uint32_t ukuran) {
    const uint32_t rc = MemoryInline::Read32Slow(s + 12), masuk = MemoryInline::Read32Slow(kMasukan);
    uint8_t *const o = ukuran ? const_cast<uint8_t *>(guest_ptr(tujuan, ukuran)) : nullptr;
    const uint8_t *const in = guest_ptr(masuk, 16);
    if (!o || !in || MemoryInline::Read32Slow(s + 48) != rc) return false;
    // bukan static: di tengah pekerjaan thread game lain boleh berjalan dan ikut membuka berkas
    Kerja *w = static_cast<Kerja *>(std::malloc(sizeof(Kerja)));
    if (!w) return false;
    if (!w->huruf.muat(s + 12) || !w->panjang.muat(s + 48)) { std::free(w); return false; }
    g_muatSampai = host_us() + 300000;   // hanya pemuatan yang memperbesar cadangan suara: di permainan biasa suara tetap cepat menyusul
    std::memset(w->kamus, 0, sizeof w->kamus);
    Rentang z{MemoryInline::Read32Slow(rc), MemoryInline::Read32Slow(rc + 4), in};
    uint32_t pos = 0, lalu = 0, pjg = 0;
    for (uint32_t kali = 0; pos < ukuran;) {
        if ((++kali & 1023) == 0) sela(c);
        const uint32_t h = w->huruf.baca(z);
        if (h >= 1024) { o[pos++] = uint8_t(h); pjg = 1; }
        else {
            const auto &k = w->kamus[o[lalu]];
            const uint32_t i = (k.i + h) & 511;
            if (h < 512) {
                pjg = w->panjang.baca(z);
                if (pjg < 3) { const int byte = 4 - int(pjg); pjg = 0; for (int b = 0; b < byte; b++) pjg = pjg << 8 | w->panjang.baca(z); }
                pjg--;
            } else pjg = k.panjang[i];
            const uint32_t dari = k.letak[i];
            if (int32_t(pjg) > 0) {
                if (dari >= pos || pjg > ukuran - pos) { host_log("[kompres] data rusak di %u dari %u", pos, ukuran); break; }
                uint8_t *t = o + pos;
                const uint8_t *a = o + dari;
                if (pos - dari >= pjg) std::memcpy(t, a, pjg);
                else for (uint32_t b = 0; b < pjg; b++) t[b] = a[b];
                pos += pjg;
            }
        }
        if (pos && lalu < pos - 1) {
            auto &k = w->kamus[o[lalu]];
            k.letak[k.i] = lalu + 1;
            k.panjang[k.i] = pjg;
            k.i = (k.i + 1) & 511;
            lalu = pos - 1;
        }
    }
    MemoryInline::Write32Slow(kMasukan, masuk + uint32_t(z.in - in));
    MemoryInline::Write32Slow(rc, z.lebar);
    MemoryInline::Write32Slow(rc + 4, z.kode);
    c->gpr[3] = pjg;
    std::free(w);
    return true;
}
