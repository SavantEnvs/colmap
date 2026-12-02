// Fuzzes colmap::LoadSiftFeaturesFromTextFile, the feature_importer text format (header count/dim, then x y scale orientation + descriptor per line).
#include <exception>

#include "colmap/feature/sift.h"
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
  colmap_fuzz::InitLogging();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  colmap_fuzz::ScratchDir dir;
  const auto path = dir.Write("features.txt", data, size);
  try {
    colmap::FeatureKeypoints keypoints;
    colmap::FeatureDescriptors descriptors;
    colmap::LoadSiftFeaturesFromTextFile(path, &keypoints, &descriptors);
  } catch (const std::exception&) {
  }
  return 0;
}
