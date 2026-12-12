#include "nqueens.h"

#include <cstdint>
#include <vector>

namespace {

static bool canonicalPrefix(int n, int depth, const int pos[12],
                            const int rowForCol[12]) {
  for (int transform = 1; transform < 8; ++transform) {
    for (int row = 0; row < n; ++row) {
      if (row >= depth) break;

      int sourceRow = -1;
      int transformedCol = -1;
      switch (transform) {
        case 1:
          sourceRow = row;
          transformedCol = n - 1 - pos[sourceRow];
          break;
        case 2:
          sourceRow = n - 1 - row;
          if (sourceRow >= depth) break;
          transformedCol = n - 1 - pos[sourceRow];
          break;
        case 3:
          sourceRow = n - 1 - row;
          if (sourceRow >= depth) break;
          transformedCol = pos[sourceRow];
          break;
        case 4:
          sourceRow = rowForCol[row];
          if (sourceRow < 0 || sourceRow >= depth) break;
          transformedCol = n - 1 - sourceRow;
          break;
        case 5:
          sourceRow = rowForCol[row];
          if (sourceRow < 0 || sourceRow >= depth) break;
          transformedCol = sourceRow;
          break;
        case 6:
          sourceRow = rowForCol[n - 1 - row];
          if (sourceRow < 0 || sourceRow >= depth) break;
          transformedCol = sourceRow;
          break;
        case 7:
          sourceRow = rowForCol[n - 1 - row];
          if (sourceRow < 0 || sourceRow >= depth) break;
          transformedCol = n - 1 - sourceRow;
          break;
      }

      if (sourceRow < 0 || sourceRow >= depth) break;
      if (pos[row] > transformedCol) return false;
      if (pos[row] < transformedCol) break;
    }
  }
  return true;
}

static void transformBoard(int n, const int pos[12], int transform,
                           int transformed[12]) {
  for (int row = 0; row < n; ++row) {
    const int col = pos[row];
    int transformedRow = row;
    int transformedCol = col;
    switch (transform) {
      case 1:
        transformedCol = n - 1 - col;
        break;
      case 2:
        transformedRow = n - 1 - row;
        transformedCol = n - 1 - col;
        break;
      case 3:
        transformedRow = n - 1 - row;
        break;
      case 4:
        transformedRow = col;
        transformedCol = n - 1 - row;
        break;
      case 5:
        transformedRow = col;
        transformedCol = row;
        break;
      case 6:
        transformedRow = n - 1 - col;
        transformedCol = row;
        break;
      case 7:
        transformedRow = n - 1 - col;
        transformedCol = n - 1 - row;
        break;
    }
    transformed[transformedRow] = transformedCol;
  }
}

static void appendOrbit(int n, const int pos[12],
                        std::vector<std::vector<int>>& solutions,
                        int& outputCount) {
  int transformed[12];
  int previousBoard[12];
  for (int transform = 0; transform < 8; ++transform) {
    transformBoard(n, pos, transform, transformed);
    bool duplicate = false;
    for (int previous = 0; previous < transform && !duplicate; ++previous) {
      transformBoard(n, pos, previous, previousBoard);
      bool equal = true;
      for (int row = 0; row < n; ++row) {
        if (previousBoard[row] != transformed[row]) {
          equal = false;
          break;
        }
      }
      duplicate = equal;
    }

    if (!duplicate) {
      solutions[outputCount++] =
          std::vector<int>(transformed, transformed + n);
    }
  }
}

[[gnu::hot, gnu::flatten]] static void iterativeDfsV7(
    int n, int startRow, std::uint32_t full, std::uint32_t rootColumns,
    std::uint32_t rootDiagonalLeft, std::uint32_t rootDiagonalRight,
    int pos[12], int rowForCol[12], std::uint32_t availStack[12],
    std::uint32_t colsStack[12], std::uint32_t d1Stack[12],
    std::uint32_t d2Stack[12],
    std::vector<std::vector<int>>& solutions, int& outputCount) {
  int row = startRow;
  std::uint32_t columns = rootColumns;
  std::uint32_t diagonalLeft = rootDiagonalLeft;
  std::uint32_t diagonalRight = rootDiagonalRight;
  colsStack[row] = columns;
  d1Stack[row] = diagonalLeft;
  d2Stack[row] = diagonalRight;
  availStack[row] =
      full & ~(columns | diagonalLeft | diagonalRight);

  if (!canonicalPrefix(n, row, pos, rowForCol)) return;

  while (row >= 1) {
    if (row == n - 2 && availStack[row] != 0) {
      std::uint32_t firstRowChoices = availStack[row];
      while (firstRowChoices != 0) {
        const std::uint32_t firstBit =
            firstRowChoices & (0U - firstRowChoices);
        firstRowChoices ^= firstBit;
        pos[row] = __builtin_ctz(static_cast<unsigned int>(firstBit));
        rowForCol[pos[row]] = row;

        const std::uint32_t leafColumns = columns | firstBit;
        const std::uint32_t leafDiagonalLeft =
            ((diagonalLeft | firstBit) << 1) & full;
        const std::uint32_t leafDiagonalRight =
            (diagonalRight | firstBit) >> 1;
        std::uint32_t lastRowChoices =
            full & ~(leafColumns | leafDiagonalLeft | leafDiagonalRight);

        while (lastRowChoices != 0) {
          const std::uint32_t lastBit =
              lastRowChoices & (0U - lastRowChoices);
          lastRowChoices ^= lastBit;
          pos[row + 1] = __builtin_ctz(static_cast<unsigned int>(lastBit));
          rowForCol[pos[row + 1]] = row + 1;
          if (canonicalPrefix(n, n, pos, rowForCol))
            appendOrbit(n, pos, solutions, outputCount);
          rowForCol[pos[row + 1]] = -1;
        }
        rowForCol[pos[row]] = -1;
      }

      availStack[row] = 0;
      continue;
    }

    if (availStack[row] == 0) {
      if (row == 1) break;
      rowForCol[pos[row - 1]] = -1;
      --row;
      columns = colsStack[row];
      diagonalLeft = d1Stack[row];
      diagonalRight = d2Stack[row];
      continue;
    }

    const std::uint32_t bit =
        availStack[row] & (0U - availStack[row]);
    availStack[row] ^= bit;
    pos[row] = __builtin_ctz(static_cast<unsigned int>(bit));
    rowForCol[pos[row]] = row;
    if (!canonicalPrefix(n, row + 1, pos, rowForCol)) {
      rowForCol[pos[row]] = -1;
      continue;
    }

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
  std::vector<std::vector<int>> solutions(kSolutionCounts[n]);
  if (n == 1) {
    solutions[0].push_back(0);
    return solutions;
  }
  if (n < 4) return solutions;

  int outputCount = 0;
  int pos[12]{};
  int rowForCol[12];
  for (int col = 0; col < 12; ++col) rowForCol[col] = -1;
  std::uint32_t availStack[12]{};
  std::uint32_t colsStack[12]{};
  std::uint32_t d1Stack[12]{};
  std::uint32_t d2Stack[12]{};
  const std::uint32_t full = (1U << n) - 1U;

  for (int col = 0; col < n / 2; ++col) {
    const std::uint32_t bit = 1U << col;
    pos[0] = col;
    rowForCol[col] = 0;
    iterativeDfsV7(n, 1, full, bit, (bit << 1) & full, bit >> 1, pos,
                   rowForCol, availStack, colsStack, d1Stack, d2Stack,
                   solutions, outputCount);
    rowForCol[col] = -1;
  }

  if (n % 2 != 0) {
    const int middle = n / 2;
    const std::uint32_t bit = 1U << middle;
    pos[0] = middle;
    rowForCol[middle] = 0;
    const std::uint32_t diagonalLeft = (bit << 1) & full;
    const std::uint32_t diagonalRight = bit >> 1;
    const std::uint32_t rowOneAvailable =
        full & ~(bit | diagonalLeft | diagonalRight);
    for (int col = 0; col < middle; ++col) {
      const std::uint32_t rowBit = 1U << col;
      if ((rowOneAvailable & rowBit) == 0) continue;
      pos[1] = col;
      rowForCol[col] = 1;
      iterativeDfsV7(n, 2, full, bit | rowBit,
                     ((diagonalLeft | rowBit) << 1) & full,
                     (diagonalRight | rowBit) >> 1, pos, rowForCol,
                     availStack, colsStack, d1Stack, d2Stack, solutions,
                     outputCount);
      rowForCol[col] = -1;
    }
    rowForCol[middle] = -1;
  }

  solutions.resize(outputCount);
  return solutions;
}
