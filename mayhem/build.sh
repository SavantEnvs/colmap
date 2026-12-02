#!/usr/bin/env bash
# mayhem/build.sh — build COLMAP's fuzz harnesses (sanitized) and a subset of its gtest suite
# (normal flags). Re-runnable and offline: PoseLib/faiss come from /opt/toolchains/deps (Dockerfile).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
# Parallelism: MAYHEM_JOBS if set, else nproc capped at one job per 2.5 GiB of the container's
# cgroup memory limit -- sanitized -g compiles of COLMAP's Eigen/Ceres/faiss-heavy sources peak
# well above 1.5 GiB each, and 8 at once overrun a 12 GiB cap (the OOM-killed compile looks
# like a plain "ninja: build stopped" with no compiler error).
if [ -z "${MAYHEM_JOBS:-}" ]; then
  MAYHEM_JOBS=$(nproc)
  mem_limit=$(cat /sys/fs/cgroup/memory.max 2>/dev/null || echo max)
  if [ "$mem_limit" != max ] && [ "$mem_limit" -gt 0 ] 2>/dev/null; then
    mem_jobs=$(( mem_limit / (2560 * 1024 * 1024) ))
    [ "$mem_jobs" -ge 1 ] || mem_jobs=1
    [ "$mem_jobs" -lt "$MAYHEM_JOBS" ] && MAYHEM_JOBS=$mem_jobs
  fi
fi
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS
cd "$SRC"

POSELIB_SRC=$(ls -d /opt/toolchains/deps/poselib-*/src | head -1)
FAISS_SRC=$(ls -d /opt/toolchains/deps/faiss-*/src | head -1)

# Options shared by both builds: no GUI/GPU/ONNX/CGAL/downloads, no IPO, and no ccache launcher
# (the grader brings its own compile cache). Boost 1.88 comes from apt; PoseLib/faiss offline.
COMMON_OPTS=(
  -GNinja -DCMAKE_BUILD_TYPE=RelWithDebInfo
  -DGUI_ENABLED=OFF -DOPENGL_ENABLED=OFF -DCUDA_ENABLED=OFF -DONNX_ENABLED=OFF
  -DCGAL_ENABLED=OFF -DDOWNLOAD_ENABLED=OFF -DIPO_ENABLED=OFF -DCCACHE_ENABLED=OFF
  -DUNINSTALL_ENABLED=OFF -DFETCH_BOOST=OFF -DMVS_ENABLED=ON
  -DBoost_ROOT=/usr/lib/x86_64-linux-gnu/cmake/Boost-1.88.0
  -DFETCHCONTENT_SOURCE_DIR_POSELIB="$POSELIB_SRC"
  -DFETCHCONTENT_SOURCE_DIR_FAISS="$FAISS_SRC"
  -DFETCHCONTENT_FULLY_DISCONNECTED=ON
)

# mayhem/lsan_off.cc (LeakSanitizer off, SPEC §6.2 item 15) is linked into every fuzz and
# -standalone binary via mayhem/CMakeLists.txt.
# 1) Fuzz build: COLMAP (and its fetched deps) instrumented with ASan+UBSan+SanCov, DWARF 3.
FUZZ_FLAGS="$SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
mkdir -p "$SRC/build-fuzz"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$SRC/build-fuzz/standalone_main.o"
cmake -S "$SRC/mayhem" -B "$SRC/build-fuzz" "${COMMON_OPTS[@]}" \
  -DCMAKE_C_FLAGS="$FUZZ_FLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_FLAGS" \
  -DCMAKE_C_FLAGS_RELWITHDEBINFO="-O1" -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O1" \
  -DFUZZ_ENGINE="$LIB_FUZZING_ENGINE" \
  -DLSAN_OFF_SRC="$SRC/mayhem/lsan_off.cc" \
  -DSTANDALONE_MAIN_OBJ="$SRC/build-fuzz/standalone_main.o" \
  -DFUZZ_OUT_DIR="$SRC"
cmake --build "$SRC/build-fuzz" -j"$MAYHEM_JOBS" --target colmap_fuzzers

# 2) Upstream's own gtest suites for the parsers the harnesses reach, with normal flags.
TEST_TARGETS=(
  colmap_scene_database_test colmap_scene_reconstruction_io_test colmap_scene_rig_test
  colmap_util_ply_test colmap_sensor_bitmap_test colmap_geometry_sim3_test
  colmap_mvs_mat_test colmap_mvs_depth_map_test colmap_mvs_normal_map_test colmap_mvs_model_test
)
cmake -S "$SRC" -B "$SRC/build-test" "${COMMON_OPTS[@]}" -DTESTS_ENABLED=ON \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS" \
  -DCMAKE_C_FLAGS_RELWITHDEBINFO="-O1 -g0" -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O1 -g0"
cmake --build "$SRC/build-test" -j"$MAYHEM_JOBS" --target "${TEST_TARGETS[@]}"
