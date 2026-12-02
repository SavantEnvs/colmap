// Fuzzes COLMAP's binary sparse-model readers (rigs/cameras/frames/images/points3D .bin) through
// their std::istream overloads, in the order Reconstruction::ReadBinary uses, then writes the
// model back out. Input framing: up to five sections, each a little-endian uint32 length
// followed by that many bytes, in the order cameras, rigs, frames, images, points3D.
#include <cstring>
#include <exception>
#include <sstream>

#include "colmap/scene/reconstruction.h"
#include "colmap/scene/reconstruction_io_binary.h"
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
  colmap_fuzz::InitLogging();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string sections[5];
  for (int i = 0; i < 5 && size > 0; ++i) {
    if (size < 4) break;
    uint32_t len;
    std::memcpy(&len, data, 4);
    data += 4;
    size -= 4;
    if (len > size) len = static_cast<uint32_t>(size);
    sections[i].assign(reinterpret_cast<const char*>(data), len);
    data += len;
    size -= len;
  }
  colmap::Reconstruction reconstruction;
  try {
    std::istringstream cameras(sections[0]);
    colmap::ReadCamerasBinary(reconstruction, cameras);
    if (!sections[1].empty()) {
      std::istringstream rigs(sections[1]);
      colmap::ReadRigsBinary(reconstruction, rigs);
    }
    if (!sections[2].empty()) {
      std::istringstream frames(sections[2]);
      colmap::ReadFramesBinary(reconstruction, frames);
    }
    std::istringstream images(sections[3]);
    colmap::ReadImagesBinary(reconstruction, images);
    std::istringstream points(sections[4]);
    colmap::ReadPoints3DBinary(reconstruction, points);

    std::ostringstream out;
    colmap::WriteRigsBinary(reconstruction, out);
    colmap::WriteCamerasBinary(reconstruction, out);
    colmap::WriteFramesBinary(reconstruction, out);
    colmap::WriteImagesBinary(reconstruction, out);
    colmap::WritePoints3DBinary(reconstruction, out);
    reconstruction.ComputeMeanTrackLength();
    reconstruction.ComputeMeanReprojectionError();
  } catch (const std::exception&) {
  }
  return 0;
}
