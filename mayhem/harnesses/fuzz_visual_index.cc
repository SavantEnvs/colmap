// Fuzzes colmap::retrieval::VisualIndex::Read, the vocabulary-tree index file reader (header, faiss index, inverted index/file entries).
#include <exception>

#include "colmap/retrieval/visual_index.h"
#include "fuzz_common.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
  colmap_fuzz::InitLogging();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  colmap_fuzz::ScratchDir dir;
  const auto path = dir.Write("vocab_tree.bin", data, size);
  try {
    auto index = colmap::retrieval::VisualIndex::Read(path);
    if (index) {
      index->Write(dir.path() / "out.bin");
    }
  } catch (const std::exception&) {
  }
  return 0;
}
