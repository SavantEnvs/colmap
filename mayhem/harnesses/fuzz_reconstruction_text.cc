// Fuzzes COLMAP's text sparse-model readers (cameras.txt, rigs.txt, frames.txt, images.txt,
// points3D.txt) through their std::istream overloads, in the order Reconstruction::ReadText
// uses, then writes the model back out. Input framing: the five files concatenated in the order
// cameras, rigs, frames, images, points3D, separated by NUL bytes (text files carry no NULs).
#include <exception>
#include <sstream>

#include "colmap/scene/reconstruction.h"
#include "colmap/scene/reconstruction_io_text.h"
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
  colmap_fuzz::InitLogging();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string sections[5];
  const std::string in(reinterpret_cast<const char*>(data), size);
  size_t pos = 0;
  for (int i = 0; i < 5 && pos <= in.size(); ++i) {
    const size_t end = (i == 4) ? std::string::npos : in.find('\0', pos);
    if (end == std::string::npos) {
      sections[i] = in.substr(pos);
      break;
    }
    sections[i] = in.substr(pos, end - pos);
    pos = end + 1;
  }
  colmap::Reconstruction reconstruction;
  try {
    std::istringstream cameras(sections[0]);
    colmap::ReadCamerasText(reconstruction, cameras);
    if (!sections[1].empty()) {
      std::istringstream rigs(sections[1]);
      colmap::ReadRigsText(reconstruction, rigs);
    }
    if (!sections[2].empty()) {
      std::istringstream frames(sections[2]);
      colmap::ReadFramesText(reconstruction, frames);
    }
    std::istringstream images(sections[3]);
    colmap::ReadImagesText(reconstruction, images);
    std::istringstream points(sections[4]);
    colmap::ReadPoints3DText(reconstruction, points);

    std::ostringstream out;
    colmap::WriteRigsText(reconstruction, out);
    colmap::WriteCamerasText(reconstruction, out);
    colmap::WriteFramesText(reconstruction, out);
    colmap::WriteImagesText(reconstruction, out);
    colmap::WritePoints3DText(reconstruction, out);
    reconstruction.ComputeMeanTrackLength();
    reconstruction.ComputeMeanReprojectionError();
  } catch (const std::exception&) {
  }
  return 0;
}
