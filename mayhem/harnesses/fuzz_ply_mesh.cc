// Fuzzes COLMAP's PLY mesh reader (colmap::HasPlyMeshFaces + ReadPlyMesh, incl. texture coords), then writes the mesh back.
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
    colmap::HasPlyMeshFaces(path);
    const auto mesh = colmap::ReadPlyMesh(path);
    colmap::WriteBinaryPlyMesh(dir.path() / "out.ply", mesh);
    colmap::WriteTextPlyMesh(dir.path() / "out.txt.ply", mesh);
  } catch (const std::exception&) {
  }
  return 0;
}
