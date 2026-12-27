#!/usr/bin/env bash
# Dijalankan di Termux. Mengekstrak disc lalu mengemas kode game dan daftar isinya (bukan data gamenya).
#   bash ambil_data.sh [file.wbfs]
# Hasil: Basara2-Switch/game (untuk kartu SD) dan Download/Basara2-kode.zip (untuk dikirim).
set -euo pipefail
SD=${SD:-/storage/emulated/0}
WBFS=${1:-$SD/download/Basara2_English/RBSJ08.wbfs}
GAME=$SD/Basara2-Switch/game
ZIP=$SD/Download/Basara2-kode.zip
NOD=$HOME/nodtool-basara2
URL=https://github.com/encounter/nod/releases/download/v2.0.0-alpha.12/nodtool-linux-aarch64
SHA=33e801c0e4aee7e714ad84e89521f50e2f79005571b9d4779b695e44ea21ff99
gagal() { echo "GAGAL: $*"; exit 1; }

[ -r "$WBFS" ] || gagal "file tidak ada atau izin penyimpanan belum diberikan (termux-setup-storage): $WBFS"
for p in curl zip; do command -v $p >/dev/null || pkg install -y $p; done
if ! echo "$SHA  $NOD" | sha256sum -c --status 2>/dev/null; then
  curl -fL -o "$NOD" "$URL"
  echo "$SHA  $NOD" | sha256sum -c --status || gagal "nodtool rusak saat diunduh, jalankan lagi"
fi
chmod +x "$NOD"

rm -rf "$GAME" "$ZIP"      # sisa ekstrak sebelumnya
mkdir -p "$GAME" "$(dirname "$ZIP")"
butuh=$(( $(stat -c %s "$WBFS") / 1024 )); sisa=$(df -Pk "$GAME" | awk 'NR==2 {print $4}')
echo "ukuran wbfs $((butuh / 1024)) MB, sisa penyimpanan $((sisa / 1024)) MB"
[ "$sisa" -gt "$butuh" ] || gagal "penyimpanan kurang"
"$NOD" extract "$WBFS" "$GAME"
[ -s "$GAME/sys/main.dol" ] && [ -s "$GAME/sys/fst.bin" ] || gagal "sys/main.dol atau sys/fst.bin tidak ada"

K=$(mktemp -d); trap 'rm -rf "$K"' EXIT
cp -r "$GAME/sys" "$K/"
cd "$GAME"
# kode tambahan, peta simbol, dan pengenal game (Double Pack bisa punya lebih dari satu program)
find files -type f \( -iname '*.dol' -o -iname '*.rel' -o -iname '*.rso' -o -iname '*.elf' -o -iname '*.sel' \
  -o -iname '*.map' -o -iname '*.str' -o -iname '*.bin.lz' -o -iname 'opening.bnr' \) -size -20M | while IFS= read -r f; do
  mkdir -p "$K/$(dirname "$f")"; cp "$f" "$K/$f"
done
echo "menyusun daftar file..."
# ukuran, 16 byte pertama, nama
find files -type f | sort | while IFS= read -r f; do
  printf '%s %s %s\n' "$(stat -c %s "$f")" "$(head -c 16 "$f" | od -An -v -tx1 | tr -d ' \n')" "$f"
done > "$K/daftar_file.txt"
( cd "$GAME" && find . -type f -not -path './files/*' | sort ) > "$K/daftar_luar.txt"
( cd "$K" && zip -qr "$ZIP" . )
echo; echo "SELESAI: $(wc -l < "$K/daftar_file.txt") file, data game $(du -sm "$GAME" | cut -f1) MB"
ls -lh "$ZIP"
