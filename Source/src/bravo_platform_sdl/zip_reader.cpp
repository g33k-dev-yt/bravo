#include "zip_reader.h"
#include "package.h"
#include "path_utf8.h"
#include <cstring>
#include <filesystem>
#include <fstream>
#include <miniz.h>
#include <set>

namespace bravo {
namespace {
bool readArchiveBytes(const std::string& path, size_t maxBytes,
                      std::vector<std::uint8_t>& out, std::string& errorOut) {
  std::error_code ec;
  const std::filesystem::path p = pathFromUtf8(path);
  if (!std::filesystem::is_regular_file(p, ec)) {
    errorOut = "nie mozna otworzyc archiwum (uszkodzony ZIP?)";
    return false;
  }
  const auto sz = std::filesystem::file_size(p, ec);
  if (ec || sz > maxBytes) {
    errorOut = "archiwum za duze";
    return false;
  }
  std::ifstream in(p, std::ios::binary);
  if (!in) {
    errorOut = "nie mozna otworzyc archiwum (uszkodzony ZIP?)";
    return false;
  }
  out.resize(static_cast<size_t>(sz));
  if (sz > 0 && !in.read(reinterpret_cast<char*>(out.data()),
                         static_cast<std::streamsize>(sz))) {
    errorOut = "nie mozna odczytac archiwum";
    return false;
  }
  return true;
}
} // namespace

bool readZipArchive(const std::string& path, std::map<std::string, std::vector<std::uint8_t>>& out,
                    const ZipLimits& lim, std::string& errorOut) {
  std::vector<std::uint8_t> archive;
  if (!readArchiveBytes(path, lim.maxArchiveBytes, archive, errorOut)) return false;
  if (archive.empty()) {
    errorOut = "nie mozna otworzyc archiwum (uszkodzony ZIP?)";
    return false;
  }
  mz_zip_archive zip;
  std::memset(&zip, 0, sizeof(zip));
  if (!mz_zip_reader_init_mem(&zip, archive.data(), archive.size(), 0)) {
    errorOut = "nie mozna otworzyc archiwum (uszkodzony ZIP?)";
    return false;
  }
  mz_uint total = mz_zip_reader_get_num_files(&zip);
  if (total > lim.maxEntries) {
    errorOut = "za duzo wpisow w archiwum";
    mz_zip_reader_end(&zip);
    return false;
  }
  std::set<std::string> seen;
  size_t totalUncomp = 0;
  for (mz_uint i = 0; i < total; ++i) {
    mz_zip_archive_file_stat st;
    if (!mz_zip_reader_file_stat(&zip, i, &st)) { errorOut = "uszkodzone metadane ZIP"; mz_zip_reader_end(&zip); return false; }
    std::string name = st.m_filename;
    if (name.empty() || name.back() == '/') continue; // dir entry
    if (!isSafePackagePath(name)) {
      errorOut = "niebezpieczna sciezka w pakiecie: \"" + name + "\"";
      mz_zip_reader_end(&zip); return false;
    }
    if (!seen.insert(name).second) {
      errorOut = "duplikat pliku w pakiecie: \"" + name + "\"";
      mz_zip_reader_end(&zip); return false;
    }
    if (st.m_uncomp_size > lim.maxSingleFile) {
      errorOut = "plik za duzy: \"" + name + "\"";
      mz_zip_reader_end(&zip); return false;
    }
    totalUncomp += static_cast<size_t>(st.m_uncomp_size);
    if (totalUncomp > lim.maxTotalUncompressed) {
      errorOut = "pakiet za duzy po rozpakowaniu";
      mz_zip_reader_end(&zip); return false;
    }
    size_t sz = 0;
    void* data = mz_zip_reader_extract_to_heap(&zip, i, &sz, 0);
    if (!data) { errorOut = "nie udalo sie wypakowac: \"" + name + "\""; mz_zip_reader_end(&zip); return false; }
    out[name].assign(static_cast<std::uint8_t*>(data), static_cast<std::uint8_t*>(data) + sz);
    mz_free(data);
  }
  mz_zip_reader_end(&zip);
  return true;
}

bool readZipMemberUtf8(const std::string& path, const std::string& member,
                       std::vector<std::uint8_t>& out, size_t maxBytes, std::string& errorOut) {
  out.clear();
  ZipLimits lim;
  std::vector<std::uint8_t> archive;
  if (!readArchiveBytes(path, lim.maxArchiveBytes, archive, errorOut)) return false;
  if (archive.empty()) {
    errorOut = "nie mozna otworzyc archiwum (uszkodzony ZIP?)";
    return false;
  }
  mz_zip_archive zip;
  std::memset(&zip, 0, sizeof(zip));
  if (!mz_zip_reader_init_mem(&zip, archive.data(), archive.size(), 0)) {
    errorOut = "nie mozna otworzyc archiwum (uszkodzony ZIP?)";
    return false;
  }
  const int index = mz_zip_reader_locate_file(&zip, member.c_str(), nullptr, 0);
  if (index < 0) {
    errorOut = "brak pliku \"" + member + "\"";
    mz_zip_reader_end(&zip);
    return false;
  }
  mz_zip_archive_file_stat st;
  if (!mz_zip_reader_file_stat(&zip, static_cast<mz_uint>(index), &st)) {
    errorOut = "uszkodzone metadane ZIP";
    mz_zip_reader_end(&zip);
    return false;
  }
  if (st.m_uncomp_size > maxBytes) {
    errorOut = "plik za duzy: \"" + member + "\"";
    mz_zip_reader_end(&zip);
    return false;
  }
  size_t sz = 0;
  void* data = mz_zip_reader_extract_to_heap(&zip, static_cast<mz_uint>(index), &sz, 0);
  if (!data) {
    errorOut = "nie udalo sie wypakowac: \"" + member + "\"";
    mz_zip_reader_end(&zip);
    return false;
  }
  out.assign(static_cast<std::uint8_t*>(data), static_cast<std::uint8_t*>(data) + sz);
  mz_free(data);
  mz_zip_reader_end(&zip);
  return true;
}

} // namespace bravo
