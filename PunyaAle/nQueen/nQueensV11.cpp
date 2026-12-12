#include "nqueens.h"

#include <vector>

namespace {

template <int N>
static void backtrack(int row, unsigned int columns,
                      unsigned int diagonalLeft,
                      unsigned int diagonalRight, int pos[12],
                      std::vector<std::vector<int>>& solutions, int& idx) {
  constexpr unsigned int full = (1U << N) - 1U;

  if (row == N - 2) {
    unsigned int available =
        full & ~(columns | diagonalLeft | diagonalRight);
    while (available != 0U) {
      const unsigned int bit = available & (0U - available);
      available ^= bit;

      const unsigned int nextColumns = columns | bit;
      const unsigned int nextDiagonalLeft =
          ((diagonalLeft | bit) << 1) & full;
      const unsigned int nextDiagonalRight = (diagonalRight | bit) >> 1;
      unsigned int lastAvailable =
          full & ~(nextColumns | nextDiagonalLeft | nextDiagonalRight);
      if (lastAvailable == 0U) continue;

      pos[row] = __builtin_ctz(bit);
      while (lastAvailable != 0U) {
        const unsigned int lastBit = lastAvailable & (0U - lastAvailable);
        lastAvailable ^= lastBit;
        pos[row + 1] = __builtin_ctz(lastBit);

        int* dst1 = solutions[idx].data();
        int* dst2 = solutions[idx + 1].data();
        for (int r = 0; r < N; ++r) {
          dst1[r] = pos[r];
          dst2[r] = (N - 1) - dst1[r];
        }
        idx += 2;
      }
    }
    return;
  }

  unsigned int available =
      full & ~(columns | diagonalLeft | diagonalRight);
  while (available != 0U) {
    const unsigned int bit = available & (0U - available);
    available ^= bit;

    pos[row] = __builtin_ctz(bit);
    backtrack<N>(row + 1, columns | bit, ((diagonalLeft | bit) << 1) & full,
                 (diagonalRight | bit) >> 1, pos, solutions, idx);
  }
}

template <int N>
static std::vector<std::vector<int>> solveFixed() {
  constexpr unsigned int kSolutionCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  constexpr unsigned int full = (1U << N) - 1U;
  constexpr int half = N / 2;
  std::vector<std::vector<int>> solutions(kSolutionCounts[N],
                                           std::vector<int>(N));
  int idx = 0;
  int pos[12]{};

  for (int col = 0; col < half; ++col) {
    const unsigned int bit = 1U << col;
    pos[0] = col;
    backtrack<N>(1, bit, (bit << 1) & full, bit >> 1, pos, solutions, idx);
  }

  if (N % 2 != 0) {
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
      backtrack<N>(2, bit | rowBit, ((diagonalLeft | rowBit) << 1) & full,
                   (diagonalRight | rowBit) >> 1, pos, solutions, idx);
    }
  }

  return solutions;
}

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
  if (n <= 0 || n > 12) return {};
  if (n == 1) return {{0}};
  if (n == 2 || n == 3) return {};

  switch (n) {
    case 4:
      return solveFixed<4>();
    case 5:
      return solveFixed<5>();
    case 6:
      return solveFixed<6>();
    case 7:
      return solveFixed<7>();
    case 8:
      return solveFixed<8>();
    case 9:
      return solveFixed<9>();
    case 10:
      return solveFixed<10>();
    case 11:
      return solveFixed<11>();
    case 12:
      return solveFixed<12>();
    default:
      return {};
  }
}
