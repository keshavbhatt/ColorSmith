#!/usr/bin/env bash
# Draws the MSIX logos in packaging/windows/Assets from the app's scalable icon. Run it again
# whenever the icon changes, and commit the result.
#
#   packaging/windows/make-assets.sh
#
# Needs rsvg-convert (librsvg) and ImageMagick (magick).
set -euo pipefail
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
svg="$root/resources/icons/colorsmith.svg"
out="$root/packaging/windows/Assets"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$out"

icon() {  # icon <size> <file>: the icon without its margins, filling 92% of the square
    local inner=$(($1 * 92 / 100))
    rsvg-convert -w 1024 -h 1024 "$svg" -o "$tmp/whole.png"
    magick "$tmp/whole.png" -trim +repage -filter Lanczos -resize "${inner}x$inner" -background none \
        -gravity center -extent "$1x$1" -strip "PNG32:$2"
}

placed() {  # placed <width> <height> <icon size> <file>: the icon centred on a clear canvas
    icon "$3" "$tmp/icon.png"
    magick -size "$1x$2" xc:none "$tmp/icon.png" -gravity center -composite -strip "PNG32:$4"
}

for scale in 100 200; do
    f=$((scale / 100))
    icon $((44 * f)) "$out/Square44x44Logo.scale-$scale.png"
    icon $((50 * f)) "$out/StoreLogo.scale-$scale.png"
    placed $((150 * f)) $((150 * f)) $((100 * f)) "$out/Square150x150Logo.scale-$scale.png"
    placed $((310 * f)) $((150 * f)) $((100 * f)) "$out/Wide310x150Logo.scale-$scale.png"
done
for size in 16 24 32 48 256; do
    for form in "" _altform-unplated _altform-lightunplated; do
        icon "$size" "$out/Square44x44Logo.targetsize-$size$form.png"
    done
done
# The icon of the program file itself.
for size in 16 24 32 48 256; do icon "$size" "$tmp/ico-$size.png"; done
magick "$tmp"/ico-{16,24,32,48,256}.png "$root/packaging/windows/colorsmith.ico"
ls "$out"
