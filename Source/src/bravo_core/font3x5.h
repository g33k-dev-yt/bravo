#pragma once
#include <array>
#include <cstdint>
// 3x5 pixel font, glyphs are 5 rows x 3 bits (bit2=left). Covers A-Z 0-9 and basic punctuation.
namespace bravo {
inline const std::array<std::uint8_t,5>& glyphFor(char c) {
  using G = std::array<std::uint8_t,5>;
  static const G blank{0,0,0,0,0};
  static const G A{2,5,7,5,5}, B{6,5,6,5,6}, C{3,4,4,4,3}, D{6,5,5,5,6}, E{7,4,6,4,7},
    F{7,4,6,4,4}, Gc{3,4,5,5,3}, H{5,5,7,5,5}, I{7,2,2,2,7}, J{7,1,1,5,2},
    K{5,5,6,5,5}, L{4,4,4,4,7}, M{5,7,7,5,5}, N{5,7,5,5,5}, O{2,5,5,5,2},
    P{6,5,6,4,4}, Q{2,5,5,6,3}, R{6,5,6,5,5}, S{3,4,2,1,6}, T{7,2,2,2,2},
    U{5,5,5,5,7}, V{5,5,5,5,2}, W{5,5,7,7,5}, X{5,5,2,5,5}, Y{5,5,2,2,2}, Z{7,1,2,4,7};
  static const G d0{2,5,5,5,2}, d1{2,6,2,2,7}, d2{2,5,1,4,7}, d3{6,1,2,1,6}, d4{5,5,7,1,1},
    d5{7,4,6,1,6}, d6{3,4,6,5,2}, d7{7,1,1,2,2}, d8{2,5,2,5,2}, d9{2,5,3,1,6};
  static const G dot{0,0,0,0,2}, comma{0,0,0,2,4}, colon{0,2,0,2,0}, excl{2,2,2,0,2},
    quest{2,5,1,0,2}, minus{0,0,7,0,0}, plus{0,2,7,2,0}, slash{1,1,2,4,4},
    lpar{1,2,2,2,1}, rpar{4,2,2,2,4}, eq{0,7,0,7,0}, star{2,7,2,7,2}, apos{2,2,4,0,0},
    greater{4,2,1,2,4}, less{1,2,4,2,1}, lbrack{6,4,4,4,6}, rbrack{3,1,1,1,3},
    underscore{0,0,0,0,7}, percent{5,1,2,4,5}, hash{5,7,5,7,5};
  if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
  switch (c) {
    case 'A': return A; case 'B': return B; case 'C': return C; case 'D': return D;
    case 'E': return E; case 'F': return F; case 'G': return Gc; case 'H': return H;
    case 'I': return I; case 'J': return J; case 'K': return K; case 'L': return L;
    case 'M': return M; case 'N': return N; case 'O': return O; case 'P': return P;
    case 'Q': return Q; case 'R': return R; case 'S': return S; case 'T': return T;
    case 'U': return U; case 'V': return V; case 'W': return W; case 'X': return X;
    case 'Y': return Y; case 'Z': return Z;
    case '0': return d0; case '1': return d1; case '2': return d2; case '3': return d3;
    case '4': return d4; case '5': return d5; case '6': return d6; case '7': return d7;
    case '8': return d8; case '9': return d9;
    case '.': return dot; case ',': return comma; case ':': return colon;
    case '!': return excl; case '?': return quest; case '-': return minus;
    case '+': return plus; case '/': return slash; case '(': return lpar;
    case ')': return rpar; case '=': return eq; case '*': return star;
    case '\'': return apos;
    case '>': return greater; case '<': return less;
    case '[': return lbrack; case ']': return rbrack;
    case '_': return underscore; case '%': return percent; case '#': return hash;
    default: return blank;
  }
}
} // namespace bravo
