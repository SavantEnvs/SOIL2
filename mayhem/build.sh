#!/usr/bin/env bash
# mayhem/build.sh — build SOIL2's fuzz harnesses, their standalone reproducers and the self-test.
#
# SOIL2 is five C sources (src/SOIL2/*.c) with no build-time dependencies but the OpenGL headers;
# they are compiled directly (upstream's premake/CMake only produce the same static lib plus SDL2
# demo programs). The library is linked against mayhem/harnesses/glstub.c, a no-op GL stand-in, so
# the texture loaders run without a GL context; libGL is never linked.
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
LIBSRC="src/SOIL2/SOIL2.c src/SOIL2/image_DXT.c src/SOIL2/image_helper.c src/SOIL2/wfETC.c src/SOIL2/image_array.c"
OUT="$SRC/mayhem/out"            # gitignored (mayhem/.gitignore); rebuilt from scratch each run
rm -rf "$OUT"
mkdir -p "$OUT/fuzz" "$OUT/test"

# 1) The library + GL stub, sanitized and with DWARF 3, as objects shared by every harness.
objs=()
for f in $LIBSRC mayhem/harnesses/glstub.c; do
  o="$OUT/fuzz/$(basename "${f%.c}").o"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 -fsanitize=fuzzer-no-link -Isrc/SOIL2 -c "$f" -o "$o" &
  objs+=("$o")
done
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$OUT/fuzz/lsan_off.o" &
wait
objs+=("$OUT/fuzz/lsan_off.o")

# 2) Each harness twice: libFuzzer binary and run-once standalone reproducer.
for h in load_image texture dds_direct pvr_direct mobile_direct hdr_f32 cubemap atlas hdr_legacy write; do
  src="mayhem/harnesses/fuzz_$h.c"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 $LIB_FUZZING_ENGINE -Isrc/SOIL2 "$src" "${objs[@]}" -lm -o "/mayhem/fuzz_$h" &
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 -Isrc/SOIL2 "$STANDALONE_FUZZ_MAIN" "$src" "${objs[@]}" -lm -o "/mayhem/fuzz_$h-standalone" &
done
wait
for h in load_image texture dds_direct pvr_direct mobile_direct hdr_f32 cubemap atlas hdr_legacy write; do
  test -x "/mayhem/fuzz_$h" && test -x "/mayhem/fuzz_$h-standalone"
done

# 3) The self-test (functional oracle) with normal flags, no sanitizers.
$CC -O2 $COVERAGE_FLAGS -Isrc/SOIL2 mayhem/soil2_selftest.c $LIBSRC mayhem/harnesses/glstub.c -lm \
  -o "$OUT/test/soil2_selftest"

# 4) Upstream's own self-checking GL tests (CMakeLists.txt soil2_test_dds/_hdr/_mobile_compressed
#    and soil2_test_grid_atlas), normal flags, against the real libGL (Mesa llvmpipe at test time)
#    and SDL2. test_Grid finds its atlas through ResourcePath() (src/common/common.cpp), i.e. next to
#    the executable, so bin/png_sprite_sheet.png is copied there as CMake's bin/ copy step does.
tobjs=()
for f in $LIBSRC; do
  o="$OUT/test/$(basename "${f%.c}").o"
  $CC -O2 $COVERAGE_FLAGS -Isrc/SOIL2 -c "$f" -o "$o" &
  tobjs+=("$o")
done
wait
$CXX -O2 $COVERAGE_FLAGS src/test/test_Grid.cpp src/common/common.cpp "${tobjs[@]}" -lSDL2 -lGL -lm \
  -o "$OUT/test/test_Grid" &
cp bin/png_sprite_sheet.png "$OUT/test/png_sprite_sheet.png"
for t in DDS HDR MobileCompressed; do
  $CXX -O2 $COVERAGE_FLAGS "src/test/test_$t.cpp" "${tobjs[@]}" -lSDL2 -lGL -lm -o "$OUT/test/test_$t" &
done
wait
for t in DDS HDR MobileCompressed Grid; do test -x "$OUT/test/test_$t"; done
echo "build.sh: done"
