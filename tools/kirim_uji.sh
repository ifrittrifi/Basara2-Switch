#!/usr/bin/env bash
# Dijalankan di Termux sesudah ambil_data.sh. Mengirim data untuk simulasi ke cabang uji-data (repo private).
#   bash kirim_uji.sh          mulai, atau lanjutkan bila terputus
#   bash kirim_uji.sh ulang    buang hasil lama lalu mulai dari awal
# Yang dikirim: linkData.afs utuh, serta daftar isi dan awal tiap file dari linkDt01.afs dan linkDt02.afs.
set -euo pipefail
SD=${SD:-/storage/emulated/0}
F=$SD/Basara2-Switch/game/files
REMOTE=${REMOTE:-https://github.com/ifrittrifi/Basara2-Switch.git}
K=$HOME/basara2-uji
gagal() { echo "GAGAL: $*"; exit 1; }
[ "${1:-}" != ulang ] || rm -rf "$K"
for f in linkData linkDt01 linkDt02; do [ -s "$F/$f.afs" ] || gagal "$F/$f.afs tidak ada, jalankan ambil_data.sh dulu"; done
for p in git gh xz-utils:xz python:python3; do command -v "${p#*:}" >/dev/null || pkg install -y "${p%:*}"; done
if [ -z "${UJI:-}" ]; then
  gh auth status >/dev/null 2>&1 || gh auth login -h github.com -p https -w
  gh auth setup-git
fi

if [ ! -f "$K/siap" ]; then
  rm -rf "$K"; mkdir -p "$K"; cd "$K"
  sisa=$(df -Pm "$K" | awk 'NR==2 {print $4}'); echo "sisa penyimpanan $sisa MB"
  [ "$sisa" -gt "${MIN:-2000}" ] || gagal "perlu sisa penyimpanan 2 GB"
  git init -q -b uji-data
  git config user.name uji; git config user.email uji@localhost; git config core.compression 0
  git remote add origin "$REMOTE"
  echo "mengemas daftar isi..."
  python3 - "$F" sampel.bin <<'PY'
import struct, sys, os
# sampel.bin: berulang {panjang nama u32, nama, offset u64, panjang u32, isi}
d, keluar = sys.argv[1:]
with open(keluar, "wb") as o:
    for nama, awal in (("linkDt01.afs", 65536), ("linkDt02.afs", 64)):
        with open(os.path.join(d, nama), "rb") as f:
            total = f.seek(0, 2); f.seek(0)
            h = f.read(8)
            if h[:4] != b"AFS\0": sys.exit(nama + " bukan AFS")
            n = struct.unpack("<I", h[4:])[0]
            toc = f.read(n * 8 + 8)
            isi = [struct.unpack_from("<II", toc, i * 8) for i in range(n + 1)]
            pertama = min(a for a, z in isi[:n] if z)
            def tulis(a, z):
                z = min(z, total - a)
                if z <= 0: return
                f.seek(a); b = f.read(z)
                o.write(struct.pack("<I", len(nama)) + nama.encode() + struct.pack("<QI", a, len(b)) + b)
            tulis(0, pertama)
            nt = isi[n] if isi[n][1] else struct.unpack("<II", (f.seek(pertama - 8), f.read(8))[1])
            if nt[1] and nt[0] < total: tulis(*nt)
            for a, z in isi[:n]: tulis(a, min(z, awal))
            print(nama, n, "file")
PY
  xz -2 -T0 sampel.bin
  split -b 90m -d -a 2 sampel.bin.xz sampel.xz. && rm sampel.bin.xz
  echo "mengompres linkData.afs (beberapa menit)..."
  xz -2 -T0 -c "$F/linkData.afs" | split -b 90m -d -a 2 - linkData.xz.
  sha256sum *.xz.* > sha256.txt
  touch siap
fi
cd "$K"
kirim() { for i in 1 2 3 4 5; do git push -q origin uji-data && return 0; echo "  terputus, coba lagi ($i)"; sleep 5; done; gagal "tidak bisa mengirim; jalankan lagi perintah yang sama untuk melanjutkan"; }
total=$(ls *.xz.* | wc -l); n=0
for p in sampel.xz.* linkData.xz.* sha256.txt; do
  n=$((n + 1)); [ "$p" = sha256.txt ] || echo "bagian $n dari $total: $p ($(du -m "$p" | cut -f1) MB)"
  git ls-files --error-unmatch "$p" >/dev/null 2>&1 || { git add "$p"; git commit -q -m "$p"; }
  kirim
done
cd "$HOME"; rm -rf "$K"
echo "SELESAI: data uji sudah di cabang uji-data"
