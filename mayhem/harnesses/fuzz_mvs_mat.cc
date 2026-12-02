// Fuzzes COLMAP's MVS dense map readers (mvs::DepthMap / NormalMap / Mat<float>::Read, "w&h&d&" header + raw floats), the
// stereo consistency-graph reader (mvs::ConsistencyGraph::Read, same header + raw ints) and depth/normal map rendering.
#include <exception>

#include "colmap/mvs/consistency_graph.h"
#include "colmap/mvs/depth_map.h"
#include "colmap/mvs/normal_map.h"
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
  colmap_fuzz::InitLogging();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  colmap_fuzz::ScratchDir dir;
  const auto path = dir.Write("input.bin", data, size);
  try {
    colmap::mvs::DepthMap depth_map(0, 0, -1.0f, -1.0f);
    depth_map.Read(path);
    if (depth_map.GetDepth() == 1 && depth_map.GetWidth() > 0 && depth_map.GetHeight() > 0) {
      depth_map.ToBitmap(2.0f, 98.0f);
    }
    colmap::mvs::NormalMap normal_map;
    normal_map.Read(path);
    if (normal_map.GetDepth() == 3 && normal_map.GetWidth() > 0 && normal_map.GetHeight() > 0) {
      normal_map.ToBitmap();
    }
  } catch (const std::exception&) {
  }
  try {
    colmap::mvs::ConsistencyGraph consistency_graph;
    consistency_graph.Read(path);
  } catch (const std::exception&) {
  }
  return 0;
}
