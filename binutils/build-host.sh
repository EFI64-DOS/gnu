#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
set -eu
src=$(cd "$(dirname "$0")" && pwd)
case "$1" in *" "*) echo "binutils needs a work path without spaces" >&2;exit 1;; esac
mkdir -p "$1"
cd "$1"
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
export MAKEINFO=true
if [ ! -e src ]; then ln -s "$src/upstream" src; fi
shift
if [ ! -f Makefile ] || [ "$(cat .edos-options 2>/dev/null || true)" != "$*" ]; then
  CFLAGS="-O2 -g0" "$PWD/src/configure" --target=x86_64-w64-mingw32 \
    --disable-gdb --disable-gdbserver --disable-sim --disable-gprof --disable-gprofng \
    --disable-gold --disable-nls --disable-werror --disable-plugins --disable-lto \
    --disable-shared --disable-libctf --disable-multilib --without-zstd --without-debuginfod \
    --enable-static --enable-deterministic-archives --prefix="$PWD/tools" "$@"
  printf '%s\n' "$*" >.edos-options
fi
make -j8 MAKEINFO=true all-gas all-ld all-binutils
python3 "$src/prepare.py"
make -C ld -f Makefile.edos MAKEINFO=true ld-new
mkdir -p tools/bin
for name in as ld ar ranlib nm objcopy size strings strip objdump; do
  case "$name" in
    as) file=gas/as-new ;;
    ld) file=ld/ld-new ;;
    nm|strip) file=binutils/$name-new ;;
    *) file=binutils/$name ;;
  esac
  ln -sf "$PWD/$file" "tools/bin/x86_64-efi64dos-$name"
done
