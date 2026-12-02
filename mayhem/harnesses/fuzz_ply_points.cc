// Fuzzes COLMAP's PLY point-cloud reader (colmap::ReadPly; ascii and binary LE/BE), then writes the points back.
#include <exception>

#include "colmap/util/ply.h"
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
  colmap_fuzz::InitLogging();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  colmap_fuzz::ScratchDir dir;
  const auto path = dir.Write("input.ply", data, size);
  try {
    const auto points = colmap::ReadPly(path);
    colmap::WriteBinaryPlyPoints(dir.path() / "out.ply", points);
    colmap::WriteTextPlyPoints(dir.path() / "out.txt.ply", points);
  } catch (const std::exception&) {
  }
  return 0;
}
