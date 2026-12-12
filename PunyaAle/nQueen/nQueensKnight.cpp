#include "nqueens.h"

#include <cstdint>
#include <vector>

namespace {

[[gnu::hot, gnu::flatten]] static void iterativeDfsKnight(
    int n, int startRow, std::uint32_t full, std::uint32_t rootColumns,
    std::uint32_t rootDiagonalLeft, std::uint32_t rootDiagonalRight,
    bool mirror, int pos[12], int mirrorPos[12],
    std::uint32_t availStack[12], std::uint32_t colsStack[12],
    std::uint32_t d1Stack[12], std::uint32_t d2Stack[12],
    std::vector<std::vector<int>>& solutions) {
  int row = startRow;
  std::uint32_t columns = rootColumns;
  std::uint32_t diagonalLeft = rootDiagonalLeft;
  std::uint32_t diagonalRight = rootDiagonalRight;
  colsStack[row] = columns;
  d1Stack[row] = diagonalLeft;
  d2Stack[row] = diagonalRight;
  availStack[row] =
      full & ~(columns | diagonalLeft | diagonalRight);

  while (row >= 1) {
    if (row == n - 2 && availStack[row] != 0) {
      std::uint32_t firstRowChoices = availStack[row];
      const std::uint32_t previousBit = 1U << pos[row - 1];
      while (firstRowChoices != 0) {
        const std::uint32_t knightChoices =
            ((previousBit << 2) | (previousBit >> 2)) & firstRowChoices;
        const std::uint32_t choices =
            knightChoices != 0 ? knightChoices : firstRowChoices;
        const std::uint32_t firstBit = choices & (0U - choices);
        firstRowChoices ^= firstBit;
        pos[row] =
            __builtin_ctz(static_cast<unsigned int>(firstBit));

        const std::uint32_t leafColumns = columns | firstBit;
        const std::uint32_t leafDiagonalLeft =
            ((diagonalLeft | firstBit) << 1) & full;
        const std::uint32_t leafDiagonalRight =
            (diagonalRight | firstBit) >> 1;
        std::uint32_t lastRowChoices =
            full & ~(leafColumns | leafDiagonalLeft | leafDiagonalRight);

        while (lastRowChoices != 0) {
          const std::uint32_t knightLastChoices =
              ((firstBit << 2) | (firstBit >> 2)) & lastRowChoices;
          const std::uint32_t lastChoices =
              knightLastChoices != 0 ? knightLastChoices : lastRowChoices;
          const std::uint32_t lastBit = lastChoices & (0U - lastChoices);
          lastRowChoices ^= lastBit;
          pos[row + 1] =
              __builtin_ctz(static_cast<unsigned int>(lastBit));

          solutions.emplace_back(pos, pos + n);
          if (mirror) {
            for (int r = 0; r < n; ++r)
              mirrorPos[r] = n - 1 - pos[r];
            solutions.emplace_back(mirrorPos, mirrorPos + n);
          }
        }
      }

      availStack[row] = 0;
      continue;
    }

    if (availStack[row] == 0) {
      if (row == 1) break;
      --row;
      columns = colsStack[row];
      diagonalLeft = d1Stack[row];
      diagonalRight = d2Stack[row];
      continue;
    }

    const std::uint32_t previousBit = 1U << pos[row - 1];
    const std::uint32_t knightChoices =
        ((previousBit << 2) | (previousBit >> 2)) & availStack[row];
    const std::uint32_t choices =
        knightChoices != 0 ? knightChoices : availStack[row];
    const std::uint32_t bit = choices & (0U - choices);
    availStack[row] ^= bit;
    pos[row] = __builtin_ctz(static_cast<unsigned int>(bit));

    const int nextRow = row + 1;
    colsStack[nextRow] = columns | bit;
    d1Stack[nextRow] = ((diagonalLeft | bit) << 1) & full;
    d2Stack[nextRow] = (diagonalRight | bit) >> 1;
    availStack[nextRow] =
        full & ~(colsStack[nextRow] | d1Stack[nextRow] | d2Stack[nextRow]);
    columns = colsStack[nextRow];
    diagonalLeft = d1Stack[nextRow];
    diagonalRight = d2Stack[nextRow];
    row = nextRow;
  }
}

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
  if (n <= 0 || n > 12) return {};

  constexpr unsigned int kSolutionCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  std::vector<std::vector<int>> solutions;
  solutions.reserve(kSolutionCounts[n]);

  if (n == 1) {
    solutions.emplace_back(1, 0);
    return solutions;
  }
  if (n < 4) return solutions;

  int pos[12]{};
  int mirrorPos[12]{};
  std::uint32_t availStack[12]{};
  std::uint32_t colsStack[12]{};
  std::uint32_t d1Stack[12]{};
  std::uint32_t d2Stack[12]{};
  const std::uint32_t full = (1U << n) - 1U;

  for (int col = 0; col < n / 2; ++col) {
    const std::uint32_t bit = 1U << col;
    pos[0] = col;
    iterativeDfsKnight(n, 1, full, bit, (bit << 1) & full, bit >> 1, true,
                       pos, mirrorPos, availStack, colsStack, d1Stack,
                       d2Stack, solutions);
  }

  if (n % 2 != 0) {
    const int middle = n / 2;
    const std::uint32_t bit = 1U << middle;
    pos[0] = middle;
    const std::uint32_t diagonalLeft = (bit << 1) & full;
    const std::uint32_t diagonalRight = bit >> 1;
    const std::uint32_t rowOneAvailable =
        full & ~(bit | diagonalLeft | diagonalRight);
    for (int col = 0; col < middle; ++col) {
      const std::uint32_t rowBit = 1U << col;
      if ((rowOneAvailable & rowBit) == 0) continue;
      pos[1] = col;
      iterativeDfsKnight(n, 2, full, bit | rowBit,
                         ((diagonalLeft | rowBit) << 1) & full,
                         (diagonalRight | rowBit) >> 1, true, pos, mirrorPos,
                         availStack, colsStack, d1Stack, d2Stack, solutions);
    }
  }

  return solutions;
}
