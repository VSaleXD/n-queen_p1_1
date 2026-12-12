#include "nqueens.h"

#include <vector>

// Try every safe square in the current row. The three masks describe attacks
// arriving from the rows already filled.
template <int N, int Row>
static inline void backtrack(unsigned int columns, unsigned int diagonalLeft,
                             unsigned int diagonalRight, int pos[12],
                             std::vector<std::vector<int>>& solutions) {
  // N is fixed at compile time, so each board size gets its own full-board mask.
  constexpr unsigned int full = (1U << N) - 1U;
  constexpr int last = N - 1;

  // Finish the final two rows directly, avoiding two more recursive calls.
  if constexpr (Row == N - 2) {
    unsigned int available =
        full & ~(columns | diagonalLeft | diagonalRight);
    while (available != 0U) {
      // Take the lowest available column for row N - 2.
      const unsigned int bit1 = available & (0U - available);
      available ^= bit1;

      // Advance attacks once, then find safe columns in the final row.
      const unsigned int nextCols = columns | bit1;
      const unsigned int nextD1 = ((diagonalLeft | bit1) << 1) & full;
      const unsigned int nextD2 = (diagonalRight | bit1) >> 1;
      unsigned int lastAvail = full & ~(nextCols | nextD1 | nextD2);
      if (lastAvail == 0U) continue;

      pos[N - 2] = __builtin_ctz(bit1);

      while (lastAvail != 0U) {
        const unsigned int bit2 = lastAvail & (0U - lastAvail);
        lastAvail ^= bit2;
        pos[N - 1] = __builtin_ctz(bit2);

        // Save this board and its vertical mirror. The search only visits
        // first-row columns in the left half, so reflection restores the rest.
        solutions.emplace_back(pos, pos + N);

        for (int r = 0; r < N; ++r) pos[r] = last - pos[r];
        solutions.emplace_back(pos, pos + N);
        for (int r = 0; r < N; ++r) pos[r] = last - pos[r];
      }
    }
  } else {
    unsigned int available =
        full & ~(columns | diagonalLeft | diagonalRight);
    while (available != 0U) {
      const unsigned int bit = available & (0U - available);
      available ^= bit;

      // Add this queen's column and shift diagonal attacks to the next row.
      const unsigned int nextCols = columns | bit;
      const unsigned int nextD1 = ((diagonalLeft | bit) << 1) & full;
      const unsigned int nextD2 = (diagonalRight | bit) >> 1;
      // If the next row has no legal square, this branch cannot be completed.
      if ((full & ~(nextCols | nextD1 | nextD2)) == 0U) continue;

      pos[Row] = __builtin_ctz(bit);
      backtrack<N, Row + 1>(nextCols, nextD1, nextD2, pos, solutions);
    }
  }
}

template <int N>
static std::vector<std::vector<int>> solveFixed() {
  // Exact number of solutions for each supported board size. This reserves
  // the outer result vector once and avoids growing it during the search.
  constexpr unsigned int kSolutionCounts[13] = {
      0U, 1U, 0U, 0U, 2U, 10U, 4U, 40U, 92U, 352U, 724U, 2680U, 14200U};
  constexpr int half = N / 2;
  constexpr unsigned int full = (1U << N) - 1U;

  std::vector<std::vector<int>> solutions;
  solutions.reserve(kSolutionCounts[N]);
  int pos[12]{};

  // Reflection symmetry: search first-row columns in the left half only.
  for (int col = 0; col < half; ++col) {
    const unsigned int bit = 1U << col;
    pos[0] = col;
    backtrack<N, 1>(bit, (bit << 1) & full, bit >> 1, pos, solutions);
  }

  if constexpr (N % 2 != 0) {
    // For odd N, also search the middle first-row column. Row 1 is restricted
    // to the left half to avoid exploring both members of a mirror pair.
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
  // Handle the two small cases outside the general solver.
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