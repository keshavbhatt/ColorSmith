#!/usr/bin/env bash
# Grabs the store screenshots into dist/screenshots/store from the dev build, with sample palettes
# and settings of its own. Run scripts/dev-build.sh first.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$PWD/dist/screenshots/store
home=$(mktemp -d)
trap 'rm -rf "$home"' EXIT
data=$home/data/Ktechpit/ColorSmith
mkdir -p "$out" "$data" "$home/config/Ktechpit"
cat > "$data/palettes.json" <<'J'
{"currentPaletteId": "sunset", "palettes": [
 {"id": "sunset", "name": "Sunset over the bay", "colors": ["#ff1f2a52", "#ff3b1c71", "#ff6a2c91", "#ffa13a8f", "#ffe0407b", "#ffff6b5e", "#ffff9e2c", "#ffffc145", "#ffffd166", "#fffff3b0", "#ff2a9d8f", "#ff52b7a8", "#ff8fd3c7", "#ff264653", "#ff3d6478", "#ff6c8fa3", "#ffa9c1cc", "#fff4ede4"]},
 {"id": "brand", "name": "Garden website", "colors": ["#ff10312b", "#ff1c4f45", "#ff217a6d", "#ff2a9d8f", "#ff52b7a8", "#ff8fd3c7", "#ffd8efe9", "#fff7f3e8", "#ffeadfb8", "#ffe9c46a", "#fff4a261", "#ffe76f51"]}]}
J
echo '["#ffe0407b", "#ff2a9d8f", "#ff4b4fd9"]' > "$data/recent-colors.json"
# grab <file> <window> <size> dark|light [color] [format] [palette]
grab() {
    local icons=breeze scheme=BreezeLight
    unset COLORSMITH_DEBUG_DARK
    if [ "$4" = dark ]; then
        icons=breeze-dark scheme=BreezeDark
        export COLORSMITH_DEBUG_DARK=1
    fi
    install -m644 "/snap/kf6-core24/current/usr/share/color-schemes/$scheme.colors" "$home/config/kdeglobals"
    printf '[General]\nlast-color="%s"\noutput-mode=%s\n' "${5:-#e0407b}" "${6:-hex}" > "$home/config/Ktechpit/ColorSmith.conf"
    sed -i "s/\"currentPaletteId\": \"[a-z]*\"/\"currentPaletteId\": \"${7:-sunset}\"/" "$data/palettes.json"
    XDG_CONFIG_HOME=$home/config XDG_DATA_HOME=$home/data QT_QPA_PLATFORM=offscreen QT_SCALE_FACTOR=1.5 COLORSMITH_DEBUG_ICONS=$icons \
        COLORSMITH_DEBUG_OPEN=$2 COLORSMITH_DEBUG_SIZE=$3 COLORSMITH_DEBUG_GRAB="$out/$1.png" \
        timeout -s KILL 30 scripts/dev-run.sh -- -style breeze > "$home/log" 2>&1 || { cat "$home/log" >&2; exit 1; }
    [ -s "$out/$1.png" ] || { echo "no grab: $1" >&2; exit 1; }
}
grab 01-color-picker main 1200x720 light
grab 02-contrast-checker contrast 1000x650 light
grab 03-gradient-maker gradient 1200x720 dark
grab 04-palettes main 1200x720 light "#2a9d8f" hsl brand
grab 05-radial-gradient radial 1200x720 dark
