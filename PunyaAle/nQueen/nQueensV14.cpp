#include "nqueens.h"

#include <vector>

namespace {

template <int N>
static inline void pushBoard(std::vector<std::vector<int>>& solutions,
                             int& idx, const int board[N]) {
  solutions[idx++] = std::vector<int>(board, board + N);
}

template <int N>
static void transformPartial(const int pos[12], int depth, int transform,
                             int mapped[12]) {
  constexpr int last = N - 1;
  for (int r = 0; r < N; ++r) mapped[r] = -1;

  for (int r = 0; r < depth; ++r) {
    const int c = pos[r];
    int newRow;
    int newCol;
    switch (transform) {
      case 0:
        newRow = r;
        newCol = c;
        break;
      case 1:
        newRow = c;
        newCol = last - r;
        break;
      case 2:
        newRow = last - r;
        newCol = last - c;
        break;
      case 3:
        newRow = last - c;
        newCol = r;
        break;
      case 4:
        newRow = r;
        newCol = last - c;
        break;
      case 5:
        newRow = last - c;
        newCol = last - r;
        break;
      case 6:
        newRow = last - r;
        newCol = c;
        break;
      default:
        newRow = c;
        newCol = r;
        break;
    }
    mapped[newRow] = newCol;
  }
}

template <int N>
static bool isCanonicalPrefix(const int pos[12], int depth) {
  int mapped[12];
  for (int transform = 1; transform < 8; ++transform) {
    transformPartial<N>(pos, depth, transform, mapped);
    for (int r = 0; r < depth; ++r) {
      if (mapped[r] < 0 || pos[r] < mapped[r]) break;
      if (pos[r] > mapped[r]) return false;
    }
  }
  return true;
}

template <int N>
static void emitOrbit(const int pos[12],
                      std::vector<std::vector<int>>& solutions, int& idx) {
  int orbit[8][12];
  int orbitSize = 0;
  int mapped[12];

  for (int transform = 0; transform < 8; ++transform) {
    transformPartial<N>(pos, N, transform, mapped);
    bool duplicate = false;
    for (int previous = 0; previous < orbitSize; ++previous) {
      bool same = true;
      for (int r = 0; r < N; ++r) {
        if (orbit[previous][r] != mapped[r]) {
          same = false;
          break;
        }
      }
      if (same) {
        duplicate = true;
        break;
      }
    }
    if (duplicate) continue;

    for (int r = 0; r < N; ++r) orbit[orbitSize][r] = mapped[r];
    ++orbitSize;
    pushBoard<N>(solutions, idx, mapped);
  }
}

template <int N, int Row>
static void backtrack(unsigned int columns, unsigned int diagonalLeft,
                      unsigned int diagonalRight, int pos[12],
                      std::vector<std::vector<int>>& solutions, int& idx) {
  constexpr unsigned int full = (1U << N) - 1U;

  if constexpr (Row == N) {
    if (isCanonicalPrefix<N>(pos, N)) {
      emitOrbit<N>(pos, solutions, idx);
    }
  } else {
    if (!isCanonicalPrefix<N>(pos, Row)) return;

    unsigned int available =
        full & ~(columns | diagonalLeft | diagonalRight);
    while (available != 0U) {
      const unsigned int bit = available & (0U - available);
      available ^= bit;
      pos[Row] = __builtin_ctz(bit);
      backtrack<N, Row + 1>(
          columns | bit, ((diagonalLeft | bit) << 1) & full,
          (diagonalRight | bit) >> 1, pos, solutions, idx);
    }
  }
}

template <int N>
static std::vector<std::vector<int>> solveFixed() {
  constexpr unsigned int kSolutionCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  constexpr int half = N / 2;
  constexpr unsigned int full = (1U << N) - 1U;
  std::vector<std::vector<int>> solutions(kSolutionCounts[N]);
  int idx = 0;
  int pos[12]{};

  for (int col = 0; col < half; ++col) {
    const unsigned int bit = 1U << col;
    pos[0] = col;
    backtrack<N, 1>(bit, (bit << 1) & full, bit >> 1, pos, solutions, idx);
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
