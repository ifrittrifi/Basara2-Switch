// Fungsi SDK yang diganti atau dicatat (lewat -Wl,--wrap). Kodenya sama persis dengan Rune-Frontier (alamat.h).
#define ASLI(addr) extern "C" void __real_func_##addr(CpuContext *);
TRACE(8035AA5C, "OSExceptionInit")
TRACE(8035FFAC, "__OSInterruptInit")
TRACE(80362688, "__OSThreadInit")
// perpindahan thread (threads.inc)
ASLI(80362E88)
SKIP(80362E88, "OSCreateThread", (thread_forget(c->gpr[3]), __real_func_80362E88(c)))
extern "C" void __wrap_func_8035C620(CpuContext *c) { thread_save_context(c); }
extern "C" void __wrap_func_8035C6A0(CpuContext *c) { thread_load_context(c); }
// tempat menyela thread yang berputar tanpa tidur (vi.inc)
ASLI(8035FF64)
extern "C" void __wrap_func_8035FF64(CpuContext *c) { __real_func_8035FF64(c); sela(c); }   // OSRestoreInterrupts
ASLI(804071A8)
extern "C" void __wrap_func_804071A8(CpuContext *c) { __real_func_804071A8(c); sela(c); }   // buka kunci CRI
// disc
ASLI(80366790)
static void dvd_open_catat(uint32_t nama) {   // game membuka ulang AFS untuk tiap berkas: cukup beberapa yang pertama
    static int n;
    if (n++ < 12) host_log("[dvd] open \"%s\"", guest_str(nama).c_str());
}
SKIP(80366790, "DVDOpen", (dvd_open_catat(c->gpr[3]), __real_func_80366790(c)))
SKIP(80366C20, "DVDReadAsyncPrio", dvd_read_async(c))
SKIP(80366D08, "DVDReadPrio", c->gpr[3] = dvd_read(c->gpr[3], c->gpr[4], c->gpr[5], c->gpr[6]))
// pemeriksaan drive di dalam putaran pemuat berkas: server CRI dijalankan dari sini (vi.inc)
ASLI(803597D8)
extern "C" void __wrap_func_803597D8(CpuContext *c) { __real_func_803597D8(c); cri_pompa(c); }
// CRI berputar menunggu status ini saat membatalkan bacaan (803FF344)
ASLI(8036AA34)
extern "C" void __wrap_func_8036AA34(CpuContext *c) { while (dvd_deliver(c)) {} __real_func_8036AA34(c); }   // DVDGetCommandBlockStatus
SKIP(8036AAFC, "DVDGetDriveStatus", c->gpr[3] = 0)
SKIP(8036AF4C, "DVDCancel", ([](CpuContext *x) { while (dvd_deliver(x)) {} x->gpr[3] = 0; }(c)))
// grafis
TRACE(8037ED8C, "GXInit")
ASLI(803828C4)
SKIP(803828C4, "GXCopyDisp", (__real_func_803828C4(c), gx_flush()))
SKIP(803817EC, "GXDrawDone", gx_draw_done())
// breakpoint FIFO dan token (gxsync.inc)
ASLI(803804E8)
SKIP(803804E8, "GXEnableBreakPt", (gx_bp_pasang(c->gpr[3]), __real_func_803804E8(c)))
ASLI(80380588)
SKIP(80380588, "GXDisableBreakPt", (gx_bp_lepas(), __real_func_80380588(c)))
ASLI(8038172C)
SKIP(8038172C, "GXSetDrawSync", (gx_token_tulis(c->gpr[3] & 0xFFFF), __real_func_8038172C(c)))
SKIP(803817E0, "GXReadDrawSync", c->gpr[3] = gx_token_baca())
// tulang dan kulit karakter (kulit.inc)
ASLI(801657C4)
extern "C" void __wrap_func_801657C4(CpuContext *c) { KULIT("titik", kulit_titik, __real_func_801657C4, c->gpr[5], c->gpr[6] * 12, 4); }
ASLI(8016574C)
extern "C" void __wrap_func_8016574C(CpuContext *c) { KULIT("normal", kulit_normal, __real_func_8016574C, c->gpr[5], c->gpr[6] * 6, 2); }
ASLI(80165844)
extern "C" void __wrap_func_80165844(CpuContext *c) { KULIT("matriks", kulit_matriks, __real_func_80165844, MemoryInline::Read32Slow(c->gpr[13] - 21856), c->gpr[5] * 48, 4); }
// suara: chip DSP tidak ada, pencampurannya di ax.inc
SKIP(8035BBA8, "__OSInitAudioSystem", (void)0)
SKIP(80372278, "__AI_SRC_INIT", (void)0)
SKIP(803740CC, "__AXOutInitDSP", (void)0)
// gema: kiriman aux belum dicampur ax.inc, jadi efek ini hanya mengolah hening (55% CPU thread suara)
extern "C" void __wrap_func_80376514(CpuContext *) {}   // AXFXReverbHiExpCallback
extern "C" void __wrap_func_80371F30(CpuContext *c) { g_aiAlamat = c->gpr[3] & 0x3FFFFFFF; g_aiPanjang = c->gpr[4]; }   // AIInitDMA
// IOS
SKIP(803A18D4, "IOS_Open", c->gpr[3] = ios_open_path(c->gpr[3]))
SKIP(803A17BC, "IOS_OpenAsync", ios_open_async(c))
SKIP(803A1AB4, "IOS_Close", ios_close(c, false))
SKIP(803A19F4, "IOS_CloseAsync", ios_close(c, true))
SKIP(803A2184, "IOS_Ioctl", ios_ioctl(c))
SKIP(803A204C, "IOS_IoctlAsync", ios_ioctl_async(c))
SKIP(803A24D4, "IOS_Ioctlv", ios_ioctlv(c))
SKIP(803A23F0, "IOS_IoctlvAsync", ios_ioctlv_async(c))
SKIP(803A1B5C, "IOS_ReadAsync", ios_rw(c, true, false))
SKIP(803A1C5C, "IOS_Read", ios_rw(c, false, false))
SKIP(803A1D64, "IOS_WriteAsync", ios_rw(c, true, true))
SKIP(803A1E64, "IOS_Write", ios_rw(c, false, true))
SKIP(803A1F6C, "IOS_SeekAsync", ios_seek_async(c))
// Wii Remote: Bluetooth tidak ada, Classic Controller selalu terpasang di kanal 1 (pad.inc)
SKIP(803AADF0, "WUD_tunggu_bluetooth", c->gpr[3] = 0)
SKIP(803D827C, "WPADGetStatus", c->gpr[3] = 3)   // WPAD_STATE_SETUP; KPADInit (803EA650) menunggunya
SKIP(803D94FC, "WPADProbe", wpad_probe(c))
SKIP(803E9EF0, "KPADRead", kpad_read(c))
SKIP(803D9A2C, "WPADControlMotor", (void)0)
// pesan game: OSReport dicatat sekali tiap jenis (di Wii eceran tidak tampil di mana pun)
static void pesan_game(const char *jenis, uint32_t fmt, uint32_t lr) {
    static uint32_t sudah[60], n;
    for (uint32_t i = 0; i < n; i++)
        if (sudah[i] == fmt) return;
    if (n >= 60) return;
    sudah[n++] = fmt;
    std::string teks = guest_str(fmt);
    for (char &ch : teks)
        if (ch == '\n' || ch == '\r') ch = ' ';
    host_log("[game] %s lr=0x%08X: %s", jenis, lr, teks.c_str());
}
SKIP(8035CBEC, "OSReport", pesan_game("OSReport", c->gpr[3], c->lr))
// Kamera 3D: semua proyeksi perspektif dibuat 802BF3F4 dengan rasio 4:3 (1,42857 x 0,93333), padahal layarnya 16:9 sehingga
// model melebar 33%. Bidang pandang mendatar diperlebar menjadi 16:9; tinggi gambarnya tetap.
ASLI(802BF3F4)
extern "C" void __wrap_func_802BF3F4(CpuContext *c) {
    const uint32_t m = c->gpr[3];
    __real_func_802BF3F4(c);
    MemoryInline::WriteFloat32Slow(m, MemoryInline::ReadFloat32Slow(m) * 0.75f);
}
// cheat (cheat.inc)
#include "cheat.inc"
ASLI(8021F384)
extern "C" void __wrap_func_8021F384(CpuContext *c) { const uint32_t p = c->gpr[3]; __real_func_8021F384(c); cheat_pemain(p); cheat_regen(c, p); }
ASLI(8002F33C)
extern "C" void __wrap_func_8002F33C(CpuContext *c) { __real_func_8002F33C(c); cheat_data(); }
ASLI(80030310)
extern "C" void __wrap_func_80030310(CpuContext *c) { __real_func_80030310(c); cheat_data(); }
ASLI(80155C84)
extern "C" void __wrap_func_80155C84(CpuContext *c) { __real_func_80155C84(c); cheat_data(); }
ASLI(8010CDC8)
extern "C" void __wrap_func_8010CDC8(CpuContext *c) { __real_func_8010CDC8(c); cheat_agresif(); }
ASLI(80155370)
extern "C" void __wrap_func_80155370(CpuContext *c) { __real_func_80155370(c); if (g_aiJenderal && (c->gpr[3] & 0xFF) < 2) c->gpr[3] = 2; }
ASLI(8011AF34)
extern "C" void __wrap_func_8011AF34(CpuContext *c) { const uint32_t p = c->gpr[4]; __real_func_8011AF34(c); cheat_prajurit(p); }
ASLI(8005303C)
extern "C" void __wrap_func_8005303C(CpuContext *c) { const JarakKamera jarak(c->gpr[3]); __real_func_8005303C(c); }
ASLI(80130758)
extern "C" void __wrap_func_80130758(CpuContext *c) { if (mengejar(c->gpr[3])) c->gpr[3] = 0; else __real_func_80130758(c); }
ASLI(801762C4)
extern "C" void __wrap_func_801762C4(CpuContext *c) {
    const uint32_t p = c->gpr[3] - 1488;
    if (c->gpr[4] == p + 1456 && mengejar(p)) c->gpr[3] = 0; else __real_func_801762C4(c);
}
ASLI(8024F05C)
extern "C" void __wrap_func_8024F05C(CpuContext *c) { const AiJenderal ai(c->gpr[3]); cheat_jenderal(c->gpr[3]); __real_func_8024F05C(c); }
ASLI(8024E91C)
extern "C" void __wrap_func_8024E91C(CpuContext *c) { const AiJenderal ai(c->gpr[3]); __real_func_8024E91C(c); }
// ruang memori game habis: pemanggilnya sering tidak memeriksa, jadi dicatat agar sebabnya terlihat di log
ASLI(80168378)
extern "C" void __wrap_func_80168378(CpuContext *c) {
    const uint32_t n = c->gpr[4], ruang = c->gpr[5], lr = c->lr;
    __real_func_80168378(c);
    static int kali;
    if (!c->gpr[3] && kali++ < 40) host_log("[memori] ruang %u penuh: minta %u byte, lr=0x%08X", ruang, n, lr);
}
// pembuka kompresi berkas (kompres.inc)
ASLI(803543B0)
extern "C" void __wrap_func_803543B0(CpuContext *c) {
#ifdef UJI_KOMPRES
    // simulasi: jalankan keduanya dan bandingkan isi hasilnya
    const CpuContext awal = *c;
    const uint32_t s = c->gpr[3], o = c->gpr[4], n = c->gpr[5], rc = MemoryInline::Read32Slow(s + 12);
    const uint32_t m = MemoryInline::Read32Slow(kMasukan), a = MemoryInline::Read32Slow(rc), b = MemoryInline::Read32Slow(rc + 4);
    const uint64_t t0 = host_us();
    const bool ok = kompres_buka(c, s, o, n);
    const uint64_t t1 = host_us();
    const uint32_t m2 = MemoryInline::Read32Slow(kMasukan);
    const uint8_t *p = guest_ptr(o, n);
    const std::vector<uint8_t> h(p, p + n);
    const uint32_t r = c->gpr[3];
    *c = awal;
    MemoryInline::Write32Slow(kMasukan, m); MemoryInline::Write32Slow(rc, a); MemoryInline::Write32Slow(rc + 4, b);
    const uint64_t t2 = host_us();
    __real_func_803543B0(c);
    host_log("[kompres] %u byte ok=%d isi=%s masukan=%s r3=%s baru=%llu asli=%llu us", n, ok, std::memcmp(p, h.data(), n) ? "BEDA" : "sama", m2 == MemoryInline::Read32Slow(kMasukan) ? "sama" : "BEDA", r == c->gpr[3] ? "sama" : "BEDA", (unsigned long long)(t1 - t0), (unsigned long long)(host_us() - t2));
#else
    if (!kompres_buka(c, c->gpr[3], c->gpr[4], c->gpr[5])) __real_func_803543B0(c);
#endif
}
