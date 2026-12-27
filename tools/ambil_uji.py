#!/usr/bin/env python3
"""Dijalankan di Termux. Mengemas data game untuk simulasi menjadi zip di folder Download, untuk dikirim lewat chat.

  python ambil_uji.py                                   tahap 1: daftar isi, awal tiap file, dan file-file kecil
  python ambil_uji.py N linkData:0-5,9 linkDt01:3       tahap N: file dengan nomor itu, utuh

Tiap zip paling besar 28 MB (batas unggah chat). Isinya bagian.xz: berulang
{panjang nama u32, nama afs, offset u64, panjang u32, isi}; dibuka tools/susun_uji.py.
"""
import glob, lzma, os, struct, sys, zipfile

SD = os.environ.get("SD", "/storage/emulated/0")
F = SD + "/Basara2-Switch/game/files/"
BATAS = int(os.environ.get("BATAS", 28 << 20))
KEPING = 256 << 10


class Kemas:
    def __init__(self, tahap):
        self.nama = f"{SD}/Download/Basara2-uji{tahap}"
        for f in glob.glob(self.nama + "*.zip"): os.remove(f)
        self.n, self.hasil = 0, []
        self.baru()

    def baru(self):
        self.n += 1; self.c = lzma.LZMACompressor(preset=2); self.b = bytearray(); self.tunda = 0

    def tutup(self):
        self.b += self.c.flush()
        p = f"{self.nama}-{self.n}.zip"
        with zipfile.ZipFile(p, "w", zipfile.ZIP_STORED) as z: z.writestr("bagian.xz", bytes(self.b))
        self.hasil.append(p); print(p, f"{os.path.getsize(p) / 1048576:.1f} MB", flush=True)

    def muat(self, n):
        """Masih cukup untuk n byte walau tidak termampatkan? Data yang masih di dalam pemampat ikut dihitung."""
        return len(self.b) + self.tunda + n + 65536 < BATAS

    def tulis(self, nama, a, d):
        nama = nama.encode()
        r = struct.pack("<I", len(nama)) + nama + struct.pack("<QI", a, len(d)) + d
        x = self.c.compress(r); self.b += x
        self.tunda = 0 if len(x) > 65536 else self.tunda + len(r)


class Afs:
    def __init__(self, nama):
        self.nama = nama
        self.f = open(F + nama + ".afs", "rb")
        self.total = self.f.seek(0, 2)
        h = self.baca(0, 8)
        if h[:4] != b"AFS\0": sys.exit(nama + " bukan AFS")
        n = struct.unpack("<I", h[4:])[0]
        t = self.baca(8, n * 8 + 8)
        self.isi = [struct.unpack_from("<II", t, i * 8) for i in range(n)]
        self.awal = min(a for a, z in self.isi if z)
        self.ekor = struct.unpack_from("<II", t, n * 8)      # tabel nama file
        if not self.ekor[1]: self.ekor = struct.unpack("<II", self.baca(self.awal - 8, 8))
        if self.ekor[0] + self.ekor[1] > self.total: self.ekor = (0, 0)

    def baca(self, a, z):
        self.f.seek(a); return self.f.read(z)


def tahap1():
    k = Kemas(1)
    semua = [(Afs("linkData"), 256), (Afs("linkDt01"), 4096), (Afs("linkDt02"), 64)]
    for s, awal in semua:
        print(s.nama, len(s.isi), "file", flush=True)
        k.tulis(s.nama, 0, s.baca(0, s.awal))
        if s.ekor[1]: k.tulis(s.nama, s.ekor[0], s.baca(*s.ekor))
        for a, z in s.isi:
            if z: k.tulis(s.nama, a, s.baca(a, min(z, awal)))
    s = semua[0][0]; n = 0
    for z, a in sorted((z, a) for a, z in s.isi if z > 256):      # sisa tempat: file utuh dari yang terkecil
        if not k.muat(z): break
        k.tulis(s.nama, a, s.baca(a, z)); n += 1
    print(n, "file kecil ikut")
    k.tutup(); return k


def tahap(n, daftar):
    k = Kemas(n)
    for x in daftar:
        nama, nomor = x.split(":"); s = Afs(nama)
        for r in nomor.split(","):
            i, _, j = r.partition("-")
            for q in range(int(i), int(j or i) + 1):
                a, z = s.isi[q]
                for o in range(0, z, KEPING):
                    m = min(KEPING, z - o)
                    if not k.muat(m): k.tutup(); k.baru()
                    k.tulis(nama, a + o, s.baca(a + o, m))
    k.tutup(); return k


if __name__ == "__main__":
    if not os.path.exists(F + "linkData.afs"): sys.exit("GAGAL: " + F + "linkData.afs tidak ada, jalankan ambil_data.sh dulu")
    k = tahap(sys.argv[1], sys.argv[2:]) if len(sys.argv) > 2 else tahap1()
    print("SELESAI. Kirim", len(k.hasil), "file Basara2-uji dari folder Download ke chat")
