// Uji pengatur skala dengan beban GPU tiruan: g++ -O2 -Iruntime sim/uji_skala.cpp -o /tmp/uji_skala && /tmp/uji_skala
#include "skala.h"
#include <stdio.h>
#include <stdlib.h>
struct Lama {   // aturan sebelumnya
    float kini = 2; int tenang = 0, ringan = 0;
    void hasil(float us, float, bool) {
        if (tenang > 0) tenang--;
        ringan = us < 11000 ? ringan + 1 : 0;
        if (us > 14500 && tenang <= 0) { kini = std::max(1.0f, kini * sqrtf(12500 / us)); tenang = 5; }
        else if (ringan >= 45 && tenang <= 0) { kini = std::min(2.0f, kini + 0.125f); tenang = 5; }
    }
};
// beban saat skala 2: dasar + ledakan jurus tiap 5 detik; `satuan` = waktu sebenarnya / waktu yang terbaca aturan
template <class A> void jalan(const char *nama, float puncak, int lama, float satuan, float dasar) {
    A a; srand(1);
    float us[3] = {}, sk[3] = {}, rendah = 9;
    double selesai[3] = {}, gpu = 0, lalu = 0, jml = 0;
    long tampil[3] = {};                                               // penyegaran saat tiap frame muncul (FIFO, 3 gambar)
    int hilang = 0, n = 0;
    for (int i = 0; i < 60 * 60; i++) {
        const int s = i % 3;
        const double t = std::max({selesai[s], tampil[(i + 1) % 3] * 16667.0, lalu});   // slot kosong dan ada gambar kosong
        const double dt = t - lalu;
        lalu = t;
        if (i >= 3) a.hasil(us[s] / satuan, sk[s], dt > 20000);
        const int f = int(t / 16667) % 300;
        const float berat = f >= 60 && f < 60 + lama ? puncak * (0.8f + 0.2f * sinf(f * 0.3f)) : dasar + rand() % 1500;
        us[s] = 1500 + (berat - 1500) * a.kini * a.kini / 4; sk[s] = a.kini;
        gpu = std::max(gpu, t) + us[s]; selesai[s] = gpu;
        const long akhir = tampil[(i + 2) % 3], muncul = std::max(akhir + 1, long(ceil(gpu / 16667)));
        if (i > 3) hilang += int(muncul - akhir - 1);
        tampil[s] = muncul;
        rendah = std::min(rendah, a.kini); jml += a.kini; n++;
    }
    printf("%s puncak %.0f ms selama %d frame, dasar %.0f: hilang %.1f per 5 dtk, skala terendah %.2f rata2 %.2f\n", nama, puncak / 1000, lama, dasar / 1000, hilang / (lalu / 5e6), rendah, jml / n);
}
int main() {
    const float k = 625.0f / 384.0f;     // penghitung GPU Tegra X1: satu tik = 625/384 ns, driver melaporkan 1
    for (float b : {9000.f, 11500.f}) for (float p : {28000.f, 34000.f, 42000.f}) for (int d : {40, 100}) { jalan<Lama>("lama", p, d, k, b); jalan<AturSkala>("baru", p, d, 1, b); }
}
