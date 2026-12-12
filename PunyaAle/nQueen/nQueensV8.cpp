#include "nqueens.h"

#include <cstdint>
#include <vector>

namespace {

[[gnu::hot, gnu::flatten]] static void backtrackMirror(
    int n, int row, std::uint32_t columns, std::uint32_t diagonalLeft,
    std::uint32_t diagonalRight, std::uint32_t full, int pos[12],
    int mirrorPos[12], std::vector<std::vector<int>>& solutions) {
  if (row == n) {
    solutions.emplace_back(pos, pos + n);
    solutions.emplace_back(mirrorPos, mirrorPos + n);
    return;
  }

  std::uint32_t available =
      full & ~(columns | diagonalLeft | diagonalRight);
  while (available != 0) {
    const std::uint32_t bit = available & (0U - available);
    available ^= bit;
    const int col = __builtin_ctz(static_cast<unsigned int>(bit));
    pos[row] = col;
    mirrorPos[row] = n - 1 - col;

    const std::uint32_t nextColumns = columns | bit;
    const std::uint32_t nextDiagonalLeft =
        ((diagonalLeft | bit) << 1) & full;
    const std::uint32_t nextDiagonalRight = (diagonalRight | bit) >> 1;

    if (row == n - 2) {
      std::uint32_t lastRowAvailable =
          full & ~(nextColumns | nextDiagonalLeft | nextDiagonalRight);
      while (lastRowAvailable != 0) {
        const std::uint32_t lastBit =
            lastRowAvailable & (0U - lastRowAvailable);
        lastRowAvailable ^= lastBit;
        const int lastCol =
            __builtin_ctz(static_cast<unsigned int>(lastBit));
        pos[row + 1] = lastCol;
        mirrorPos[row + 1] = n - 1 - lastCol;
        solutions.emplace_back(pos, pos + n);
        solutions.emplace_back(mirrorPos, mirrorPos + n);
      }
    } else {
      backtrackMirror(n, row + 1, nextColumns, nextDiagonalLeft,
                      nextDiagonalRight, full, pos, mirrorPos, solutions);
    }
  }
}

static void backtrackSingle(int n, int row, std::uint32_t columns,
                            std::uint32_t diagonalLeft,
                            std::uint32_t diagonalRight, std::uint32_t full,
                            int pos[12],
                            std::vector<std::vector<int>>& solutions) {
  if (row == n) {
    solutions.emplace_back(pos, pos + n);
    return;
  }

  std::uint32_t available =
      full & ~(columns | diagonalLeft | diagonalRight);
  while (available != 0) {
    const std::uint32_t bit = available & (0U - available);
    available ^= bit;
    pos[row] = __builtin_ctz(static_cast<unsigned int>(bit));
    backtrackSingle(n, row + 1, columns | bit,
                    ((diagonalLeft | bit) << 1) & full,
                    (diagonalRight | bit) >> 1, full, pos, solutions);
  }
}

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
  if (n <= 0 || n > 12) return {};

  constexpr unsigned int kSolutionCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  std::vector<std::vector<int>> solutions;
  solutions.reserve(kSolutionCounts[n]);

  int pos[12]{};
  int mirrorPos[12]{};
  const std::uint32_t full = (1U << n) - 1U;

  if (n == 1) {
    backtrackSingle(n, 0, 0, 0, 0, full, pos, solutions);
    return solutions;
  }
  if (n < 4) return solutions;

  for (int col = 0; col < n / 2; ++col) {
    const std::uint32_t bit = 1U << col;
    pos[0] = col;
    mirrorPos[0] = n - 1 - col;
    backtrackMirror(n, 1, bit, (bit << 1) & full, bit >> 1, full, pos,
                    mirrorPos, solutions);
  }

  if (n % 2 != 0) {
    const int middle = n / 2;
    const std::uint32_t bit = 1U << middle;
    const std::uint32_t diagonalLeft = (bit << 1) & full;
    const std::uint32_t diagonalRight = bit >> 1;
    const std::uint32_t available =
        full & ~(bit | diagonalLeft | diagonalRight);
    pos[0] = middle;
    mirrorPos[0] = middle;

    for (int col = 0; col < middle; ++col) {
      const std::uint32_t rowBit = 1U << col;
      if ((available & rowBit) == 0) continue;
      pos[1] = col;
      mirrorPos[1] = n - 1 - col;
      backtrackMirror(n, 2, bit | rowBit,
                      ((diagonalLeft | rowBit) << 1) & full,
                      (diagonalRight | rowBit) >> 1, full, pos, mirrorPos,
                      solutions);
    }
  }

  return solutions;
}
