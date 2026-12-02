// Shared helpers for the COLMAP fuzz harnesses.
#pragma once

#include <glog/logging.h>

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <unistd.h>

namespace colmap_fuzz {

// Silence glog once per process; the level is not changed by any input.
inline void InitLogging() {
  FLAGS_logtostderr = true;
  FLAGS_minloglevel = 3;
  FLAGS_stderrthreshold = 3;
}

// A per-input scratch directory under $TMPDIR (default /tmp), removed on destruction.
class ScratchDir {
 public:
  ScratchDir() {
    const char* tmp = std::getenv("TMPDIR");
    std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/colmap_fuzz_XXXXXX";
    if (mkdtemp(tmpl.data()) == nullptr) std::abort();
    path_ = tmpl;
  }
  ~ScratchDir() {
    std::error_code ec;
    std::filesystem::remove_all(path_, ec);
  }
  const std::filesystem::path& path() const { return path_; }

  // Writes bytes to <dir>/<name> and returns the path.
  std::filesystem::path Write(const std::string& name, const uint8_t* data, size_t size) const {
    const std::filesystem::path p = path_ / name;
    std::ofstream f(p, std::ios::binary);
    f.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(size));
    f.close();
    return p;
  }

 private:
  std::filesystem::path path_;
};

}  // namespace colmap_fuzz
