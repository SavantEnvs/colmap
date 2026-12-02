// Generates the committed seed corpora under mayhem/<target>/testsuite/ from COLMAP's own writers
// (synthetic dataset, database, PLY, MVS maps, bitmap, visual index). Not a fuzz target; run by
// hand when the seeds need refreshing: build-fuzz/colmap_seedgen <out_dir>.
// The fuzz_mvs_vis seeds and fuzz_mvs_mat/consistency_graph.bin are hand-written (layout in the harnesses).
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>

#include "colmap/feature/types.h"
#include "colmap/geometry/sim3.h"
#include "colmap/mvs/depth_map.h"
#include "colmap/mvs/normal_map.h"
#include "colmap/retrieval/visual_index.h"
#include "colmap/scene/database.h"
#include "colmap/scene/reconstruction.h"
#include "colmap/scene/reconstruction_io_binary.h"
#include "colmap/scene/reconstruction_io_text.h"
#include "colmap/scene/synthetic.h"
#include "colmap/sensor/bitmap.h"
#include "colmap/util/ply.h"

namespace fs = std::filesystem;
using namespace colmap;

static fs::path Dir(const fs::path& out, const std::string& target) {
  fs::path d = out / target / "testsuite";
  fs::create_directories(d);
  return d;
}

static std::string Slurp(const fs::path& p) {
  std::ifstream f(p, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(f), {});
}

static void Put(const fs::path& p, const std::string& s) {
  std::ofstream f(p, std::ios::binary);
  f << s;
}

static void Lp(std::string& out, const std::string& s) {
  uint32_t n = static_cast<uint32_t>(s.size());
  out.append(reinterpret_cast<const char*>(&n), 4);
  out += s;
}

int main(int argc, char** argv) {
  const fs::path out = argc > 1 ? argv[1] : "seeds";
  const fs::path tmp = fs::temp_directory_path() / "colmap_seedgen";
  fs::remove_all(tmp);
  fs::create_directories(tmp);

  // Synthetic reconstruction + database.
  SyntheticDatasetOptions opts;
  opts.num_rigs = 1;
  opts.num_cameras_per_rig = 2;
  opts.num_frames_per_rig = 2;
  opts.num_points3D = 8;
  opts.num_points2D_without_point3D = 2;
  Reconstruction rec;
  {
    auto db = Database::Open(tmp / "seed.db");
    SynthesizeDataset(opts, &rec, db.get());
    db->Close();
  }
  fs::copy_file(tmp / "seed.db", Dir(out, "fuzz_database") / "synthetic.db");

  {
    std::ostringstream c, r, f, i, p;
    WriteCamerasBinary(rec, c);
    WriteRigsBinary(rec, r);
    WriteFramesBinary(rec, f);
    WriteImagesBinary(rec, i);
    WritePoints3DBinary(rec, p);
    std::string s;
    Lp(s, c.str()); Lp(s, r.str()); Lp(s, f.str()); Lp(s, i.str()); Lp(s, p.str());
    Put(Dir(out, "fuzz_reconstruction_binary") / "synthetic.bin", s);
  }
  {
    std::ostringstream c, r, f, i, p;
    WriteCamerasText(rec, c);
    WriteRigsText(rec, r);
    WriteFramesText(rec, f);
    WriteImagesText(rec, i);
    WritePoints3DText(rec, p);
    std::string s = c.str() + '\0' + r.str() + '\0' + f.str() + '\0' + i.str() + '\0' + p.str();
    Put(Dir(out, "fuzz_reconstruction_text") / "synthetic.txt", s);
  }

  // PLY points and meshes.
  std::vector<PlyPoint> points;
  for (int k = 0; k < 4; ++k) {
    PlyPoint pt;
    pt.x = k; pt.y = 2.f * k; pt.z = -k; pt.nx = 0; pt.ny = 0; pt.nz = 1;
    pt.r = 10 * k; pt.g = 20; pt.b = 30;
    points.push_back(pt);
  }
  WriteBinaryPlyPoints(Dir(out, "fuzz_ply_points") / "points_bin.ply", points);
  WriteTextPlyPoints(Dir(out, "fuzz_ply_points") / "points_txt.ply", points);
  PlyTexturedMesh mesh;
  mesh.mesh.vertices = {PlyMeshVertex(0, 0, 0), PlyMeshVertex(1, 0, 0), PlyMeshVertex(0, 1, 0)};
  mesh.mesh.faces = {PlyMeshFace(0, 1, 2)};
  WriteBinaryPlyMesh(Dir(out, "fuzz_ply_mesh") / "mesh_bin.ply", mesh);
  WriteTextPlyMesh(Dir(out, "fuzz_ply_mesh") / "mesh_txt.ply", mesh);
  mesh.face_uvs = {0, 0, 1, 0, 0, 1};
  mesh.texture_file = "texture.png";
  WriteTextPlyMesh(Dir(out, "fuzz_ply_mesh") / "mesh_tex.ply", mesh);

  // MVS depth/normal maps.
  mvs::DepthMap dm(4, 3, 0.5f, 2.0f);
  for (size_t y = 0; y < 3; ++y)
    for (size_t x = 0; x < 4; ++x) dm.Set(y, x, 0.5f + 0.1f * (x + y));
  dm.Write(Dir(out, "fuzz_mvs_mat") / "depth.bin");
  mvs::NormalMap nm(2, 2);
  for (size_t y = 0; y < 2; ++y)
    for (size_t x = 0; x < 2; ++x) {
      nm.Set(y, x, 0, 0.f); nm.Set(y, x, 1, 0.f); nm.Set(y, x, 2, -1.f);
    }
  nm.Write(Dir(out, "fuzz_mvs_mat") / "normal.bin");

  // Bitmap: small JPEG/PNG, plus a JPEG with an IPTC APP13 block holding an empty field.
  Bitmap bm(8, 8, true);
  for (int y = 0; y < 8; ++y)
    for (int x = 0; x < 8; ++x) bm.SetPixel(x, y, BitmapColor<uint8_t>(x * 30, y * 30, 100));
  bm.SetMetaData("Exif:FocalLength", "4.5");
  bm.SetMetaData("Make", "Fuzz");
  bm.SetMetaData("Model", "Cam");
  bm.Write(Dir(out, "fuzz_bitmap") / "small.jpg");
  bm.Write(Dir(out, "fuzz_bitmap") / "small.png");
  {
    std::string jpeg = Slurp(Dir(out, "fuzz_bitmap") / "small.jpg");
    const std::string city = "Chapel Hill";
    std::string iptc = {'\x1c', '\x02', '\x05', '\x00', '\x00', '\x1c', '\x02', '\x5a', '\x00',
                        static_cast<char>(city.size())};
    iptc += city;
    std::string res = "8BIM";
    res += std::string("\x04\x04\x00\x00", 4);
    const uint32_t n = iptc.size();
    res += static_cast<char>(n >> 24); res += static_cast<char>(n >> 16);
    res += static_cast<char>(n >> 8); res += static_cast<char>(n);
    res += iptc;
    if (iptc.size() % 2) res += '\0';
    std::string payload = std::string("Photoshop 3.0") + '\0' + res;
    const uint16_t seg = payload.size() + 2;
    std::string app13 = {'\xff', '\xed', static_cast<char>(seg >> 8), static_cast<char>(seg)};
    app13 += payload;
    jpeg.insert(2, app13);
    Put(Dir(out, "fuzz_bitmap") / "iptc_empty_field.jpg", jpeg);
  }

  // Rig config JSON.
  Put(Dir(out, "fuzz_rig_config") / "rig.json",
      "[\n  {\n    \"cameras\": [\n      {\"image_prefix\": \"left/\", \"ref_sensor\": true},\n"
      "      {\"image_prefix\": \"right/\", \"cam_from_rig_rotation\": [1, 0, 0, 0],\n"
      "       \"cam_from_rig_translation\": [0.1, 0, 0],\n"
      "       \"camera_model_name\": \"PINHOLE\", \"camera_params\": [500, 500, 320, 240]}\n"
      "    ]\n  }\n]\n");

  // SIFT text features: header "N 128", then x y scale orientation + 128 descriptor values.
  {
    std::ostringstream s;
    s << "2 128\n";
    for (int k = 0; k < 2; ++k) {
      s << 10 + k << " " << 20 + k << " 1.5 0.25";
      for (int d = 0; d < 128; ++d) s << " " << (d * 7 + k) % 256;
      s << "\n";
    }
    Put(Dir(out, "fuzz_sift_text") / "features.txt", s.str());
  }

  // Sim3 transform file.
  Sim3d(2.0, Eigen::Quaterniond(1, 0, 0, 0), Eigen::Vector3d(1, 2, 3))
      .ToFile(Dir(out, "fuzz_sim3") / "transform.txt");

  // Tiny vocabulary-tree index.
  {
    auto index = retrieval::VisualIndex::Create(128);
    retrieval::VisualIndex::BuildOptions bo;
    bo.num_visual_words = 8;
    bo.num_threads = 1;
    FeatureDescriptorsFloat desc(FeatureExtractorType::SIFT,
                                 FeatureDescriptorsFloatData::Random(64, 128));
    index->Build(bo, desc);
    index->Write(Dir(out, "fuzz_visual_index") / "vocab_tree.bin");
  }

  fs::remove_all(tmp);
  return 0;
}
