// Fuzzes colmap::Bitmap::Read (OpenImageIO decode + metadata), the EXIF/GPS getters, and Bitmap::Write back to JPEG (re-emitting the source metadata, e.g. IPTC fields).
#include <exception>

#include "colmap/sensor/bitmap.h"
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
  colmap_fuzz::InitLogging();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  colmap_fuzz::ScratchDir dir;
  const auto path = dir.Write("input.jpg", data, size);
  try {
    colmap::Bitmap bitmap;
    if (bitmap.Read(path, /*as_rgb=*/true)) {
      bitmap.ExifOrientation();
      bitmap.ExifCameraModel();
      bitmap.ExifFocalLength();
      bitmap.ExifLatitude();
      bitmap.ExifLongitude();
      bitmap.ExifAltitude();
      bitmap.Write(dir.path() / "out.jpg");
      colmap::Bitmap grey = bitmap.CloneAsGrey();
      grey.Write(dir.path() / "out.png");
    }
  } catch (const std::exception&) {
  }
  return 0;
}
