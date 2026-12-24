#!/bin/sh
# Runs a test away from the desktop it is started on: no windows on the screen, the clipboard left
# alone, and no session bus, or with --bus one of its own. Only the test itself gets the libraries
# a dev run asks for (COLORSMITH_TEST_LIBS): the host's shell and bus programs break with them.
if [ "$1" = "--bus" ]; then
    shift
    exec dbus-run-session -- "$0" --on-bus "$@"
fi
if [ "$1" = "--on-bus" ]; then
    shift
    export COLORSMITH_PRIVATE_BUS=1
fi
export QT_QPA_PLATFORM=offscreen
unset WAYLAND_DISPLAY DISPLAY
if [ "${COLORSMITH_PRIVATE_BUS:-}" != "1" ]; then
    export DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent
fi
exec env ${COLORSMITH_TEST_LIBS:+LD_LIBRARY_PATH="$COLORSMITH_TEST_LIBS"} "$@"
