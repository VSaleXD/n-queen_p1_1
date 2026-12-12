#include "nqueens.h"

#include <vector>

static void backtrack(int n, int row, unsigned int full,
                      unsigned int columns, unsigned int diagonalLeft,
                      unsigned int diagonalRight, int pos[12],
                      std::vector<std::vector<int>>& solutions) {
  const int last = n - 1;
  if (row == n - 2) {
    unsigned int available =
        full & ~(columns | diagonalLeft | diagonalRight);
    while (available != 0U) {
      const unsigned int bit1 = available & (0U - available);
      available ^= bit1;

      const unsigned int nextCols = columns | bit1;
      const unsigned int nextD1 = ((diagonalLeft | bit1) << 1) & full;
      const unsigned int nextD2 = (diagonalRight | bit1) >> 1;
      unsigned int lastAvailable = full & ~(nextCols | nextD1 | nextD2);
      if (lastAvailable == 0U) continue;

      pos[row] = __builtin_ctz(bit1);
      while (lastAvailable != 0U) {
        const unsigned int bit2 = lastAvailable & (0U - lastAvailable);
        lastAvailable ^= bit2;
        pos[last] = __builtin_ctz(bit2);

        solutions.emplace_back(pos, pos + n);
        for (int r = 0; r < n; ++r) pos[r] = last - pos[r];
        solutions.emplace_back(pos, pos + n);
        for (int r = 0; r < n; ++r) pos[r] = last - pos[r];
      }
    }
    return;
  }

  unsigned int available =
      full & ~(columns | diagonalLeft | diagonalRight);
  while (available != 0U) {
    const unsigned int bit = available & (0U - available);
    available ^= bit;

    const unsigned int nextCols = columns | bit;
    const unsigned int nextD1 = ((diagonalLeft | bit) << 1) & full;
    const unsigned int nextD2 = (diagonalRight | bit) >> 1;
    if ((full & ~(nextCols | nextD1 | nextD2)) == 0U) continue;

    pos[row] = __builtin_ctz(bit);
    backtrack(n, row + 1, full, nextCols, nextD1, nextD2, pos, solutions);
  }
}

std::vector<std::vector<int>> solveNQueens(int n) {
  if (n <= 0 || n > 12) return {};
  if (n == 1) return {{0}};
  if (n == 2 || n == 3) return {};

  constexpr unsigned int solutionCounts[13] = {
      0U, 1U, 0U, 0U, 2U, 10U, 4U, 40U, 92U, 352U, 724U, 2680U, 14200U};
  const int half = n / 2;
  const unsigned int full = (1U << n) - 1U;

  std::vector<std::vector<int>> solutions;
  solutions.reserve(solutionCounts[n]);
  int pos[12]{};

  for (int col = 0; col < half; ++col) {
    const unsigned int bit = 1U << col;
    pos[0] = col;
    backtrack(n, 1, full, bit, (bit << 1) & full, bit >> 1, pos,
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
      backtrack(n, 2, full, bit | rowBit,
                ((diagonalLeft | rowBit) << 1) & full,
                (diagonalRight | rowBit) >> 1, pos, solutions);
    }
  }

  return solutions;
}
