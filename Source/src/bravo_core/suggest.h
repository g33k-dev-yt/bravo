#pragma once
#include <string>
#include <vector>

namespace bravo {

// Typo hints shared by the VM and the lint tools (E2/E3). The algorithm and
// the distance threshold match BravoGE's easyscript_lint.cpp closestName():
// Levenshtein distance, suggest only names at distance <= 2, ties go to the
// lexicographically smaller candidate. A test checks both sides agree.
constexpr int kSuggestionMaxDistance = 2;

int editDistance(const std::string& a, const std::string& b);

// Closest candidate within kSuggestionMaxDistance, or "" when nothing is close.
std::string closestName(const std::string& name,
                        const std::vector<std::string>& candidates);

// Returns `. Czy chodzilo o "<guess>"?` when a close name exists, else "".
std::string suggestionSuffix(const std::string& name,
                             const std::vector<std::string>& candidates);

} // namespace bravo
