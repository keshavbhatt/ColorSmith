#!/usr/bin/env bash
# Runs the dev build against the kf6-core24 runtime snap: the libraries the shipped snap uses.
#
#   scripts/dev-run.sh --ctest [ctest args]   # the tests
#   scripts/dev-run.sh [--] [args]            # the app, e.g. scripts/dev-run.sh -- -style fusion
set -euo pipefail

DIR="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${COLORSMITH_BUILD_DIR:-$DIR/build/app}"

# shellcheck source=scripts/snap-runtime-env.sh
source "$DIR/scripts/snap-runtime-env.sh"

[ -d "$COLORSMITH_RT/usr/lib/x86_64-linux-gnu" ] || {
    echo "kf6-core24 runtime snap missing: sudo snap install kf6-core24" >&2; exit 1; }
[ -x "$BUILD/colorsmith" ] || {
    echo "no build in $BUILD: run scripts/dev-build.sh first" >&2; exit 1; }

colorsmith_prepare_core24_farm "$BUILD"

if [ "${1:-}" = "--ctest" ]; then
    export COLORSMITH_TEST_LIBS QT_FORCE_STDERR_LOGGING=1
    COLORSMITH_TEST_LIBS="$(colorsmith_runtime_lib_path "$BUILD")"
    cd "$BUILD"
    exec /snap/cmake/current/bin/ctest --output-on-failure "${@:2}"
fi

colorsmith_export_runtime_env "$BUILD"

if [ "${1:-}" = "--" ]; then
    shift
fi
exec "$BUILD/colorsmith" "$@"
