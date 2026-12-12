#include "nqueens.h"

#include <vector>

namespace {

template <int N>
static void backtrack(int row, unsigned int columns,
                      unsigned int diagonalLeft,
                      unsigned int diagonalRight, int pos[12],
                      std::vector<std::vector<int>>& solutions) {
  constexpr unsigned int full = (1U << N) - 1U;

  if (row == N) {
    solutions.emplace_back(pos, pos + N);
    solutions.emplace_back(N);
    int* reflected = solutions.back().data();
    for (int r = 0; r < N; ++r) {
      reflected[r] = (N - 1) - pos[r];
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
                 (diagonalRight | bit) >> 1, pos, solutions);
  }
}

template <int N>
static void solveFixed(std::vector<std::vector<int>>& solutions) {
  constexpr unsigned int full = (1U << N) - 1U;
  constexpr int half = N / 2;
  int pos[12]{};

  for (int col = 0; col < half; ++col) {
    const unsigned int bit = 1U << col;
    pos[0] = col;
    backtrack<N>(1, bit, (bit << 1) & full, bit >> 1, pos, solutions);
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
                   (diagonalRight | rowBit) >> 1, pos, solutions);
    }
  }
}

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
  if (n <= 0 || n > 12) return {};
  if (n == 1) return {{0}};
  if (n == 2 || n == 3) return {};

  constexpr unsigned int kSolutionCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  std::vector<std::vector<int>> solutions;
  solutions.reserve(kSolutionCounts[n]);

  switch (n) {
    case 4:
      solveFixed<4>(solutions);
      break;
    case 5:
      solveFixed<5>(solutions);
      break;
    case 6:
      solveFixed<6>(solutions);
      break;
    case 7:
      solveFixed<7>(solutions);
      break;
    case 8:
      solveFixed<8>(solutions);
      break;
    case 9:
      solveFixed<9>(solutions);
      break;
    case 10:
      solveFixed<10>(solutions);
      break;
    case 11:
      solveFixed<11>(solutions);
      break;
    case 12:
      solveFixed<12>(solutions);
      break;
  }

  return solutions;
}
