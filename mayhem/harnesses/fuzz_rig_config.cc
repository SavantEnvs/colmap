// Fuzzes colmap::ReadRigConfig, the rig configuration JSON reader (cameras, image prefixes, cam_from_rig poses, camera models/params).
#include <exception>

#include "colmap/scene/rig.h"
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
  colmap_fuzz::InitLogging();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  colmap_fuzz::ScratchDir dir;
  const auto path = dir.Write("rig_config.json", data, size);
  try {
    const auto configs = colmap::ReadRigConfig(path);
    size_t n = 0;
    for (const auto& c : configs) n += c.cameras.size();
    (void)n;
  } catch (const std::exception&) {
  }
  return 0;
}
