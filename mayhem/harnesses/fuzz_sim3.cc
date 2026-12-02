// Fuzzes colmap::Sim3d::FromFile (the model_aligner/model_transformer transform file) and applies the result.
#include <exception>

#include "colmap/geometry/sim3.h"
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
  colmap_fuzz::InitLogging();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  colmap_fuzz::ScratchDir dir;
  const auto path = dir.Write("transform.txt", data, size);
  try {
    const colmap::Sim3d tform = colmap::Sim3d::FromFile(path);
    const Eigen::Vector3d p = tform * Eigen::Vector3d(1.0, 2.0, 3.0);
    const colmap::Sim3d inv = colmap::Inverse(tform);
    (void)(inv * p);
    tform.ToFile(dir.path() / "out.txt");
  } catch (const std::exception&) {
  }
  return 0;
}
