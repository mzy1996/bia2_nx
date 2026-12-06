#!/bin/sh
# build.sh -- build bia2_nx.nsp with devkitARM + libnx32 (MSYS2).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
: "${DEVKITPRO:=/opt/devkitpro}"
export DEVKITPRO
export DEVKITARM="$DEVKITPRO/devkitARM"
export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"

TARGET=bia2_nx
PROGRAM_ID=0x010000000000B1A2

make -C "$HERE" -j"$(nproc)" "$@"

case " $* " in
*" clean "* | *" rt-files "*) exit 0 ;;
esac

[ -f "$HERE/$TARGET.nsp" ] || exit 0
PY=python3
command -v "$PY" >/dev/null 2>&1 || PY=python
"$PY" "$HERE/tools/check_nso.py" "$HERE/build/$TARGET.nso" "$HERE/$TARGET.elf"
"$PY" "$HERE/tools/check_npdm.py" "$HERE/$TARGET.nsp" "$PROGRAM_ID"
