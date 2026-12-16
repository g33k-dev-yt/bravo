#include "suggest.h"

namespace bravo {

int editDistance(const std::string& a, const std::string& b) {
  const size_t n = a.size();
  const size_t m = b.size();
  if (n == 0) return static_cast<int>(m);
  if (m == 0) return static_cast<int>(n);
  std::vector<int> prev(m + 1), cur(m + 1);
  for (size_t j = 0; j <= m; ++j) prev[j] = static_cast<int>(j);
  for (size_t i = 1; i <= n; ++i) {
    cur[0] = static_cast<int>(i);
    for (size_t j = 1; j <= m; ++j) {
      const int cost = a[i - 1] == b[j - 1] ? 0 : 1;
      int best = cur[j - 1] + 1;
      const int del = prev[j] + 1;
      const int sub = prev[j - 1] + cost;
      if (del < best) best = del;
      if (sub < best) best = sub;
      cur[j] = best;
    }
    prev.swap(cur);
  }
  return prev[m];
}

std::string closestName(const std::string& name,
                        const std::vector<std::string>& candidates) {
  std::string best;
  int bestDistance = kSuggestionMaxDistance + 1;
  for (const std::string& candidate : candidates) {
    const int d = editDistance(name, candidate);
    if (d < bestDistance || (d == bestDistance && candidate < best)) {
      best = candidate;
      bestDistance = d;
    }
  }
  if (bestDistance > kSuggestionMaxDistance) return "";
  return best;
}

std::string suggestionSuffix(const std::string& name,
                             const std::vector<std::string>& candidates) {
  const std::string guess = closestName(name, candidates);
  if (guess.empty()) return "";
  return ". Czy chodzilo o \"" + guess + "\"?";
}

} // namespace bravo
