#!/usr/bin/env bash
# Sourced by dev-build.sh and dev-run.sh. Provides:
#   COLORSMITH_RT                          root of the kf6-core24 runtime snap
#   colorsmith_prepare_core24_farm <build-dir>
#   colorsmith_runtime_lib_path    <build-dir>
#   colorsmith_export_runtime_env  <build-dir>
#
# A dev build compiles against the kde-qt6-core24-sdk snap and runs against the kf6-core24 snap:
# the Qt the shipped snap uses. The host's glibc and C++ runtime stay in charge, since the host
# compiler built the code.

COLORSMITH_RT=/snap/kf6-core24/current
COLORSMITH_CORE24_LIB=/snap/core24/current/usr/lib/x86_64-linux-gnu

# Some runtime libraries need Ubuntu base libraries the host may lack: link them from the core24
# base snap, leaving out the glibc family and the C++ runtime.
colorsmith_prepare_core24_farm() {
    local farm="$1/core24-libs" f b
    mkdir -p "$farm"
    for f in "$COLORSMITH_CORE24_LIB"/*.so*; do
        b="$(basename "$f")"
        case "$b" in
            libc.so*|libm.so*|libmvec.so*|libpthread.so*|libdl.so*|librt.so*|ld-linux*|\
            libresolv.so*|libnsl.so*|libnss_*|libanl.so*|libutil.so*|libBrokenLocale.so*|\
            libthread_db.so*|libstdc++.so*|libgcc_s.so*) continue ;;
        esac
        ln -sf "$f" "$farm/$b"
    done
}

colorsmith_runtime_lib_path() {
    local rt="$COLORSMITH_RT/usr/lib/x86_64-linux-gnu"
    local path="$rt:$rt/libproxy:$1/core24-libs"
    echo "$path"
}

colorsmith_export_runtime_env() {
    export LD_LIBRARY_PATH
    LD_LIBRARY_PATH="$(colorsmith_runtime_lib_path "$1")${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    export QT_PLUGIN_PATH="$COLORSMITH_RT/usr/lib/x86_64-linux-gnu/qt6/plugins:$COLORSMITH_RT/usr/lib/x86_64-linux-gnu/plugins"
    # The style and icons the snap has.
    export XDG_DATA_DIRS="$COLORSMITH_RT/usr/share:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
    # This Qt logs to journald when stderr is not a terminal; dev runs want plain stderr.
    export QT_FORCE_STDERR_LOGGING=1
}
