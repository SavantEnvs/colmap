// Fuzzes COLMAP's fused-point visibility reader (mvs::ReadPointsVisibility, the binary
// fused.ply.vis file read by the Delaunay and advancing-front meshers).
// Input layout: the first 8 bytes pick the caller's point count (the number of points the mesher
// read from fused.ply; capped at 4096 so it stays the size a real caller passes), the rest is the
// .vis file.
#include <cstring>
#include <exception>

#include "colmap/mvs/fusion.h"
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
  colmap_fuzz::InitLogging();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < sizeof(uint64_t)) return -1;
  uint64_t num_points = 0;
  std::memcpy(&num_points, data, sizeof(num_points));
  num_points %= 4097;
  colmap_fuzz::ScratchDir dir;
  const auto path = dir.Write("fused.ply.vis", data + sizeof(uint64_t), size - sizeof(uint64_t));
  try {
    const auto visibility = colmap::mvs::ReadPointsVisibility(path, num_points);
    (void)visibility;
  } catch (const std::exception&) {
  }
  return 0;
}
