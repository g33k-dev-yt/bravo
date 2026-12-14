#include "zip_reader.h"
#include "package.h"
#include <cstring>
#include <miniz.h>
#include <set>

namespace bravo {

bool readZipArchive(const std::string& path, std::map<std::string, std::vector<std::uint8_t>>& out,
                    const ZipLimits& lim, std::string& errorOut) {
  mz_zip_archive zip;
  std::memset(&zip, 0, sizeof(zip));
  if (!mz_zip_reader_init_file(&zip, path.c_str(), 0)) {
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

} // namespace bravo
