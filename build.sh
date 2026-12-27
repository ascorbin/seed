#!/bin/sh
# Build SEED with fm1-base (the submodule in base/, with felucca-bsp in base/bsp):
#   ./build.sh                    app/build/edmmachine.fwsc, a development build (identity FM-1_151600)
#   ./build.sh --release 0.01     app/build/edmmachine-0.01.fwsc (identity FM-1_1516000300)
#   ./build.sh --host             the device app in fm1-base's host simulator (plain cc, no toolchain)
# The firmware needs JieLi's toolchain (JIELI_TOOLCHAIN) and the AC79 SDK (AC79_SDK): base/README.md.
set -eu
cd "$(dirname "$0")"
[ -f base/tools/build.py ] || { echo "base/ fehlt: fm1-base (Stand 548a2b0) nach base/ klonen, mit --recursive"; exit 1; }
exec python3 base/tools/build.py app "$@"
