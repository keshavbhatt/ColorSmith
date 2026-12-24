#!/bin/sh
# Runs a test, with --bus on a D-Bus session bus of its own. Only the test itself gets the libraries
# a dev run asks for (COLORSMITH_TEST_LIBS): the host's shell and bus programs break with them.
if [ "$1" = "--bus" ]; then
    shift
    exec dbus-run-session -- "$0" --on-bus "$@"
fi
if [ "$1" = "--on-bus" ]; then
    shift
    export COLORSMITH_PRIVATE_BUS=1
fi
exec env ${COLORSMITH_TEST_LIBS:+LD_LIBRARY_PATH="$COLORSMITH_TEST_LIBS"} "$@"
