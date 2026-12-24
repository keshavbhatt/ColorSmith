#!/usr/bin/env bash
# Grabs the store screenshots into dist/screenshots/store from the dev build, with sample palettes
# and settings of its own. Build it first with
#   COLORSMITH_CMAKE_ARGS=-DCOLORSMITH_DEBUG_HOOKS=ON scripts/dev-build.sh
set -euo pipefail
cd "$(dirname "$0")/.."
out=$PWD/dist/screenshots/store
home=$(mktemp -d)
trap 'rm -rf "$home"' EXIT
mkdir -p "$out"
echo '{"screens":[{"name":"store","x":0,"y":0,"width":1920,"height":1200,"logicalDpi":96,"dpr":1}]}' > "$home/screen.json"

# grab <file> <what to open> <size> dark|light [color] [format] [palette] [view] : each in a home of its own
grab() {
    local at=$home/$1 data
    data=$at/data/Ktechpit/ColorSmith
    mkdir -p "$data" "$at/config/Ktechpit"
    cat > "$data/palettes.json" <<J
{"currentPaletteId": "${7:-sunset}", "palettes": [
 {"id": "sunset", "name": "Sunset over the bay",
  "colors": ["#ff1f2a52", "#ff3b1c71", "#ff6a2c91", "#ffa13a8f", "#ffe0407b", "#ffff6b5e", "#ffff9e2c", "#ffffc145", "#ffffd166", "#fffff3b0", "#ff2a9d8f", "#ff52b7a8", "#ff8fd3c7", "#ff264653", "#ff3d6478", "#ff6c8fa3", "#ffa9c1cc", "#fff4ede4"],
  "names": ["Night sea", "", "", "", "Sunset pink", "", "Last light", "", "", "", "", "", "", "", "", "", "", ""]},
 {"id": "brand", "name": "Garden website",
  "colors": ["#ff10312b", "#ff1c4f45", "#ff217a6d", "#ff2a9d8f", "#ff52b7a8", "#ff8fd3c7", "#ffd8efe9", "#fff7f3e8", "#ffeadfb8", "#ffe9c46a", "#fff4a261", "#ffe76f51"],
  "names": ["", "", "", "", "", "", "", "", "", "", "", ""]}]}
J
    echo '["#ffe0407b", "#ff2a9d8f", "#ff4b4fd9"]' > "$data/recent-colors.json"
    printf '[General]\nlast-color="%s"\noutput-mode=%s\npalette-view=%s\n' "${5:-#e0407b}" "${6:-hex}" "${8:-list}" \
        > "$at/config/Ktechpit/ColorSmith.conf"
    if [ "$4" = dark ]; then
        export COLORSMITH_DEBUG_DARK=1
    fi
    XDG_CONFIG_HOME=$at/config XDG_DATA_HOME=$at/data XDG_CACHE_HOME=$at/cache QT_SCALE_FACTOR=1.5 \
        QT_QPA_PLATFORM="offscreen:configfile=$home/screen.json" \
        COLORSMITH_DEBUG_OPEN=$2 COLORSMITH_DEBUG_SIZE=$3 COLORSMITH_DEBUG_GRAB="$out/$1.png" \
        timeout -s KILL 30 scripts/dev-run.sh > "$at/log" 2>&1 || { cat "$at/log" >&2; return 1; }
    [ -s "$out/$1.png" ] || { echo "no grab: $1" >&2; return 1; }
}

waiting=()
start() { grab "$@" & waiting+=($!); }
start 01-color-picker main 1200x820 light
start 02-contrast-checker contrast 1200x640 light
start 03-gradient-maker gradient 1200x720 dark
start 04-palettes main 1200x640 dark "#2a9d8f" hsl brand grid
start 05-radial-gradient radial 1200x720 light
for one in "${waiting[@]}"; do
    wait "$one"
done
