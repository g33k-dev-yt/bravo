#pragma once
#include <string>

namespace bravo {

// Atomic file replacement (B7): the content is written to "<path>.tmp", flushed
// and closed, and only then renamed over the real file. A crash or power cut
// leaves either the old file or the new one - never a half-written file.
// On Windows the rename uses MoveFileEx(MOVEFILE_REPLACE_EXISTING).
bool writeFileAtomic(const std::string& path, const std::string& content,
                     std::string* errorOut = nullptr);

} // namespace bravo
