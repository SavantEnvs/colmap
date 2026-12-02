// Fuzzes COLMAP's SQLite project database reader (Database::Open + every Read* accessor),
// including the feature/match blob decoding in ReadDynamicMatrixBlob.
#include <exception>

#include "colmap/scene/database.h"
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
  colmap_fuzz::InitLogging();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  colmap_fuzz::ScratchDir dir;
  const auto path = dir.Write("input.db", data, size);
  try {
    std::shared_ptr<colmap::Database> db = colmap::Database::Open(path);
    db->NumRigs();
    db->NumCameras();
    db->NumFrames();
    db->NumImages();
    db->NumKeypoints();
    db->NumDescriptors();
    db->NumMatches();
    db->NumInlierMatches();
    db->ReadAllRigs();
    db->ReadAllCameras();
    db->ReadAllFrames();
    db->ReadAllPosePriors();
    const std::vector<colmap::Image> images = db->ReadAllImages();
    for (const auto& image : images) {
      const colmap::image_t id = image.ImageId();
      db->ExistsImageWithName(image.Name());
      if (db->ExistsKeypoints(id)) {
        db->ReadKeypointsBlob(id);
        db->ReadKeypoints(id);
      }
      if (db->ExistsDescriptors(id)) {
        db->ReadDescriptors(id);
      }
    }
    db->ReadAllMatchesBlob();
    db->ReadAllMatches();
    db->ReadNumMatches();
    db->ReadTwoViewGeometries();
    db->ReadTwoViewGeometryNumInliers();
    db->Close();
  } catch (const std::exception&) {
  }
  return 0;
}
