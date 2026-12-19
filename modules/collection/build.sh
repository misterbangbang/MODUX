#!/usr/bin/env bash
# Rebuild with Zig clang 0.17.1, GNU build tools, CMake and Python 3 on Linux.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
ZIG_EXE="$(command -v "${ZIG_EXE:-zig}")"
JOBS="${JOBS:-6}"
cd "$ROOT"
DEPS="${MODUX_DEPS_DIR:-$ROOT/../../third_party}"
tar -xzf "$DEPS/unicorn-2.1.4.tar.gz"
tar -xzf "$DEPS/mpc-sdk-0e1866d.tar.gz"
mkdir -p toolchain
for item in "arm64 aarch64-linux-gnu.2.31 cortex_a55 aarch64 aarch64-linux-gnu" "arm32 arm-linux-gnueabihf.2.31 cortex_a17 arm arm-linux-gnueabihf"; do
 read -r name target cpu proc triple <<< "$item"
 cat > "toolchain/${name}cc" <<WRAP
#!/bin/sh
if [ "\$1" = "-dumpmachine" ]; then echo "$triple"; exit 0; fi
if [ "\$1" = "-dM" ]; then exec "$ZIG_EXE" cc -target "$target" -mcpu="$cpu" -x c "\$@"; fi
exec "$ZIG_EXE" cc -target "$target" -mcpu="$cpu" "\$@"
WRAP
 printf '#!/bin/sh\nexec "%s" ar "$@"\n' "$ZIG_EXE" > toolchain/ar
 printf '#!/bin/sh\nexec "%s" ranlib "$@"\n' "$ZIG_EXE" > toolchain/ranlib
 chmod +x toolchain/*
 cmake -S unicorn-2.1.4 -B "$name" -G 'Unix Makefiles' -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR="$proc" -DCMAKE_C_COMPILER="$ROOT/toolchain/${name}cc" -DCMAKE_AR="$ROOT/toolchain/ar" -DCMAKE_RANLIB="$ROOT/toolchain/ranlib" -DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DUNICORN_ARCH=x86 -DBUILD_SHARED_LIBS=OFF -DUNICORN_BUILD_TESTS=OFF -DUNICORN_INSTALL=OFF
 cmake --build "$name" -j "$JOBS"
done
cmake -S unicorn-2.1.4 -B native -G 'Unix Makefiles' -DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DUNICORN_ARCH=x86 -DBUILD_SHARED_LIBS=OFF -DUNICORN_BUILD_TESTS=OFF -DUNICORN_INSTALL=OFF
cmake --build native -j "$JOBS"
cat > toolchain/modux-zig <<WRAP
#!/bin/sh
if [ "\$1" = "c++" ]; then
 case " \$* " in
 *LegacyCPU.cpp*) 
   case " \$* " in
   *aarch64-linux-gnu*) lib="$ROOT/arm64/libunicorn.a";;
   *arm-linux-gnueabihf*) lib="$ROOT/arm32/libunicorn.a";;
   *) lib="$ROOT/native/libunicorn.a";;
   esac
   exec "$ZIG_EXE" "\$@" -I"$ROOT/unicorn-2.1.4/include" "\$lib" -lpthread -lm -ldl
   ;;
 esac
fi
exec "$ZIG_EXE" "\$@"
WRAP
chmod +x toolchain/modux-zig
mkdir -p modux_sdk/plugins
for name in 'Legacy Flanger' 'Legacy Tube' 'Legacy USE'; do
 cp -a "projects/$name" modux_sdk/plugins/
done
cd modux_sdk
for name in 'Legacy Flanger' 'Legacy Tube' 'Legacy USE'; do
 python3 tools/build.py "plugins/$name" --zig "$ROOT/toolchain/modux-zig"
done
cd "$ROOT"
python3 test/make_retro.py --sdk modux_sdk --inputs skin-inputs --out skins
for pair in 'flanger:Legacy Flanger' 'tube:Legacy Tube' 'use:Legacy USE'; do
 key=${pair%%:*}; name=${pair#*:}
 dst="modux_sdk/plugins/$name/build/MODUX - VST - $name"
 cp -a "skins/$key/Plugin Skins/." "$dst/Plugin Skins/"
done
