#!/usr/bin/env bash
# Põe a captura de uma janela (PrintWindow) sobre o fundo da identidade, com cantos e sombra
# Uso: moldura.sh entrada.png saida.png
set -euo pipefail
in="$1"; out="$2"
tmp=$(mktemp -d)
# PrintWindow inclui a borda invisível de redimensionar do Windows 11: 8px nas laterais e embaixo
magick "$in" -crop "$(( $(magick identify -format '%w' "$in") - 16 ))x$(( $(magick identify -format '%h' "$in") - 8 ))+8+0" +repage "$tmp/in.png"
W=$(magick identify -format '%w' "$tmp/in.png"); H=$(magick identify -format '%h' "$tmp/in.png")
pad=64
magick "$tmp/in.png" \( -size "${W}x${H}" xc:black -fill white -draw "roundrectangle 0,0,$((W-1)),$((H-1)),8,8" \) \
  -alpha off -compose CopyOpacity -composite \
  -fill none -stroke "#3a3a40" -strokewidth 1 -draw "roundrectangle 0.5,0.5,$((W-1)).5,$((H-1)).5,8,8" "$tmp/win.png"
magick "$tmp/win.png" \( +clone -background black -shadow 55x22+0+14 \) +swap -background none -layers merge +repage "$tmp/shadow.png"
SW=$(magick identify -format '%w' "$tmp/shadow.png"); SH=$(magick identify -format '%h' "$tmp/shadow.png")
BW=$((SW + 2*pad)); BH=$((SH + 2*pad - 20))
magick -size "${BW}x${BH}" gradient:"#232328-#141416"   "$tmp/shadow.png" -gravity center -geometry +0-6 -compose over -composite \
  -strip "$out"
rm -rf "$tmp"
