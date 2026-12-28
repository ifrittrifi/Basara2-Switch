// Pengatur skala gambar: menjaga GPU selesai dalam satu penyegaran tanpa menaikkan clock.
// Tidak memakai Vulkan, supaya bisa diuji di PC dengan beban tiruan (sim/uji_skala.cpp).
#pragma once
#include <algorithm>
#include <math.h>
#include <stdint.h>

struct AturSkala {
    float maks = 2, kini = 2;
    float anggaran = 14500;          // mikrodetik GPU per frame. Dipelajari: layar pernah telat = yang terukur itu sudah terlalu berat
    int ringan = 0, tunggu_naik = 40;
    uint32_t langkah = 0, turun_lalu = 0;

    // us = lama GPU frame yang digambar pada skala s0; telat = putaran tampilan ini melewati satu penyegaran
    void hasil(float us, float s0, bool telat) {
        langkah++;
        if (maks <= 1 || s0 <= 0 || us <= 0) return;
        if (telat && us > 12000) anggaran = std::max(11500.0f, std::min(anggaran, us * 0.9f));
        else anggaran = std::min(14500.0f, anggaran + 2);
        if (us > anggaran * 1.05f) {
            ringan = 0;
            const float mau = std::max(1.0f, s0 * sqrtf(anggaran / us));
            if (mau >= kini) return;
            // beban berat berulang (jurus beruntun): tahan skala rendah lebih lama, jangan bolak-balik
            if (langkah - turun_lalu > 60) tunggu_naik = turun_lalu && langkah - turun_lalu < 900 ? std::min(480, tunggu_naik * 2) : 40;
            turun_lalu = langkah;
            kini = mau;
            return;
        }
        const float naik = std::min(maks, kini + 0.0625f), rasio = naik / s0;
        ringan = us * rasio * rasio < anggaran * 0.9f ? ringan + 1 : 0;
        if (naik > kini && ringan >= tunggu_naik) { kini = naik; ringan = tunggu_naik - 10; }
    }
};
