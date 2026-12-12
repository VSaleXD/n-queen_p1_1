#include "nqueens.h"

#include <vector>

namespace {

static void backtrack(int n, int row, unsigned int columns,
                      unsigned int diagonalLeft, unsigned int diagonalRight,
                      unsigned int full, int pos[16], bool mirror,
                      std::vector<std::vector<int>>& solutions) {
  if (row == n) {
    solutions.emplace_back(pos, pos + n);

    if (mirror) {
      solutions.emplace_back(n);
      std::vector<int>& reflected = solutions.back();
      for (int r = 0; r < n; ++r) {
        reflected[r] = n - 1 - pos[r];
      }
    }
    return;
  }

  unsigned int available = full & ~(columns | diagonalLeft | diagonalRight);
  while (available != 0U) {
    const unsigned int bit = available & (0U - available);
    available ^= bit;

    pos[row] = __builtin_ctz(bit);
    backtrack(n, row + 1, columns | bit, ((diagonalLeft | bit) << 1) & full,
              (diagonalRight | bit) >> 1, full, pos, mirror, solutions);
  }
}

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
  if (n <= 0 || n > 12) return {};
  if (n == 1) return {{0}};

  constexpr unsigned int kSolutionCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  std::vector<std::vector<int>> solutions;
  solutions.reserve(kSolutionCounts[n]);

  int pos[16]{};
  const unsigned int full = (1U << n) - 1U;
  const int half = n / 2;

  for (int col = 0; col < half; ++col) {
    const unsigned int bit = 1U << col;
    pos[0] = col;
    backtrack(n, 1, bit, (bit << 1) & full, bit >> 1, full, pos, true,
              solutions);
  }

  if (n % 2 != 0) {
    const unsigned int bit = 1U << half;
    pos[0] = half;
    const unsigned int diagonalLeft = (bit << 1) & full;
    const unsigned int diagonalRight = bit >> 1;
    const unsigned int available =
        full & ~(bit | diagonalLeft | diagonalRight);

    for (int col = 0; col < half; ++col) {
      const unsigned int rowBit = 1U << col;
      if ((available & rowBit) == 0U) continue;
      pos[1] = col;
      backtrack(n, 2, bit | rowBit, ((diagonalLeft | rowBit) << 1) & full,
                (diagonalRight | rowBit) >> 1, full, pos, true, solutions);
    }
  }

  return solutions;
}