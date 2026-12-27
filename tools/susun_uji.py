#!/usr/bin/env python3
"""Susun data uji dari zip buatan ambil_uji.py menjadi folder files (berkas AFS berlubang).
  susun_uji.py <folder_files> <zip...>
Bagian yang ada dicatat di <nama>.afs.ada, agar simulasi bisa melaporkan pembacaan data yang belum dikirim."""
import lzma, os, struct, sys, zipfile
UKURAN = {"linkData": 790878208, "linkDt01": 1454065664, "linkDt02": 1879459840}

def main(d, *zips):
    os.makedirs(d, exist_ok=True)
    f, ada = {}, {}
    for n, z in UKURAN.items():
        p = f"{d}/{n}.afs"
        if not os.path.exists(p): open(p, "wb").close(); os.truncate(p, z)
        f[n] = open(p, "r+b"); q = p + ".ada"
        ada[n] = [tuple(map(int, l.split())) for l in open(q)] if os.path.exists(q) else []
    for z in zips:
        b = lzma.decompress(zipfile.ZipFile(z).read("bagian.xz")); o = 0
        while o < len(b):
            k = struct.unpack_from("<I", b, o)[0]; o += 4
            n = b[o:o+k].decode(); o += k
            if n not in UKURAN: sys.exit("data rusak")
            a, m = struct.unpack_from("<QI", b, o); o += 12
            if a + m > UKURAN[n]: sys.exit("data rusak")
            f[n].seek(a); f[n].write(b[o:o+m]); ada[n].append((a, a + m)); o += m
    for n, r in ada.items():
        g = []
        for a, e in sorted(r):
            if g and a <= g[-1][1]: g[-1][1] = max(g[-1][1], e)
            else: g.append([a, e])
        open(f"{d}/{n}.afs.ada", "w").writelines(f"{a} {e}\n" for a, e in g)
        print(n, len(g), "rentang", sum(e - a for a, e in g) >> 10, "KB")

if __name__ == "__main__": main(*sys.argv[1:])
