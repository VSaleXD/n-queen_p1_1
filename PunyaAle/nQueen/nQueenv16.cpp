#include "nqueens.h"

#include <vector>

template <int N, int Row>
static inline void backtrack(unsigned int columns, unsigned int diagonalLeft,
                             unsigned int diagonalRight, int pos[12],
                             std::vector<std::vector<int>>& solutions) {
  constexpr unsigned int full = (1U << N) - 1U;
  constexpr int lastIndex = N - 1;

  if constexpr (Row == N - 3) {
    unsigned int avail1 = full & ~(columns | diagonalLeft | diagonalRight);
    while (avail1 != 0U) {
      const unsigned int bit1 = avail1 & (0U - avail1);
      avail1 ^= bit1;

      const unsigned int c1 = columns | bit1;
      const unsigned int dl1 = ((diagonalLeft | bit1) << 1) & full;
      const unsigned int dr1 = (diagonalRight | bit1) >> 1;
      unsigned int avail2 = full & ~(c1 | dl1 | dr1);
      if (avail2 == 0U) continue;

      pos[N - 3] = __builtin_ctz(bit1);

      while (avail2 != 0U) {
        const unsigned int bit2 = avail2 & (0U - avail2);
        avail2 ^= bit2;

        const unsigned int c2 = c1 | bit2;
        const unsigned int dl2 = ((dl1 | bit2) << 1) & full;
        const unsigned int dr2 = (dr1 | bit2) >> 1;
        unsigned int avail3 = full & ~(c2 | dl2 | dr2);
        if (avail3 == 0U) continue;

        pos[N - 2] = __builtin_ctz(bit2);

        while (avail3 != 0U) {
          const unsigned int bit3 = avail3 & (0U - avail3);
          avail3 ^= bit3;
          pos[N - 1] = __builtin_ctz(bit3);

          solutions.emplace_back(pos, pos + N);

          int mirror[12];
          for (int r = 0; r < N; ++r) {
            mirror[r] = lastIndex - pos[r];
          }
          solutions.emplace_back(mirror, mirror + N);
        }
      }
    }
  } else {
    unsigned int available =
        full & ~(columns | diagonalLeft | diagonalRight);
    while (available != 0U) {
      const unsigned int bit = available & (0U - available);
      available ^= bit;

      const unsigned int nextCols = columns | bit;
      const unsigned int nextD1 = ((diagonalLeft | bit) << 1) & full;
      const unsigned int nextD2 = (diagonalRight | bit) >> 1;
      if ((full & ~(nextCols | nextD1 | nextD2)) == 0U) continue;

      pos[Row] = __builtin_ctz(bit);
      backtrack<N, Row + 1>(nextCols, nextD1, nextD2, pos, solutions);
    }
  }
}

template <int N>
static std::vector<std::vector<int>> solveFixed() {
  constexpr unsigned int kSolutionCounts[13] = {
      0U, 1U, 0U, 0U, 2U, 10U, 4U, 40U, 92U, 352U, 724U, 2680U, 14200U};
  constexpr int half = N / 2;
  constexpr unsigned int full = (1U << N) - 1U;

  std::vector<std::vector<int>> solutions;
  solutions.reserve(kSolutionCounts[N]);
  int pos[12]{};

  for (int col = 0; col < half; ++col) {
    const unsigned int bit = 1U << col;
    pos[0] = col;
    backtrack<N, 1>(bit, (bit << 1) & full, bit >> 1, pos, solutions);
  }

  if constexpr (N % 2 != 0) {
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
      backtrack<N, 2>(bit | rowBit, ((diagonalLeft | rowBit) << 1) & full,
                      (diagonalRight | rowBit) >> 1, pos, solutions);
    }
  }

  return solutions;
}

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