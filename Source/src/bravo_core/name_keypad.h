#pragma once
#include <string>

namespace bravo {

// B36: on-screen character picker so the name / rename dialog can be fully
// driven with the D-pad and A/B only (no keyboard needed on the R36S).
// Grid: 6 columns x 7 rows.
//   A B C D E F
//   G H I J K L
//   M N O P Q R
//   S T U V W X
//   Y Z 0 1 2 3
//   4 5 6 7 8 9
//   DEL OK CANCEL
inline constexpr int kKeypadCols = 6;
inline constexpr int kKeypadRows = 7;

// Returns the label of a cell, or nullptr for a padding cell (row 6 col 3..5).
inline const char* keypadLabel(int row, int col) {
  if (row < 0 || row >= kKeypadRows || col < 0 || col >= kKeypadCols) return nullptr;
  static const char* const kRows[7][6] = {
      {"A", "B", "C", "D", "E", "F"},
      {"G", "H", "I", "J", "K", "L"},
      {"M", "N", "O", "P", "Q", "R"},
      {"S", "T", "U", "V", "W", "X"},
      {"Y", "Z", "0", "1", "2", "3"},
      {"4", "5", "6", "7", "8", "9"},
      {"DEL", "OK", "CANCEL", nullptr, nullptr, nullptr},
  };
  return kRows[row][col];
}

// Keeps the cursor on a real key when moving. Returns true when it moved.
enum class KeypadAction { None, Append, Backspace, Confirm, Cancel };

inline KeypadAction keypadAction(int row, int col, char& outChar) {
  outChar = 0;
  const char* label = keypadLabel(row, col);
  if (!label) return KeypadAction::None;
  if (label[1] == '\0') { outChar = label[0]; return KeypadAction::Append; }
  if (std::string(label) == "DEL") return KeypadAction::Backspace;
  if (std::string(label) == "OK") return KeypadAction::Confirm;
  if (std::string(label) == "CANCEL") return KeypadAction::Cancel;
  return KeypadAction::None;
}

// Moves the cursor one cell, wrapping rows/columns and skipping padding cells.
inline void moveKeypad(int& row, int& col, int dRow, int dCol) {
  if (row < 0 || row >= kKeypadRows) row = 0;
  if (col < 0 || col >= kKeypadCols) col = 0;
  if (dCol != 0) {
    for (int step = 0; step < kKeypadCols; ++step) {
      col = (col + (dCol > 0 ? 1 : kKeypadCols - 1)) % kKeypadCols;
      if (keypadLabel(row, col)) return;
    }
  }
  if (dRow != 0) {
    for (int step = 0; step < kKeypadRows; ++step) {
      row = (row + (dRow > 0 ? 1 : kKeypadRows - 1)) % kKeypadRows;
      if (keypadLabel(row, col)) return;
      // If the current column is padding on the new row, try the nearest
      // valid column in that row.
      for (int c = 0; c < kKeypadCols; ++c) {
        if (keypadLabel(row, c)) { col = c; return; }
      }
    }
  }
}

} // namespace bravo
