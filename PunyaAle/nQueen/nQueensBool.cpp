#include "nqueens.h"

#include <vector>

namespace {

constexpr int kMaxN = 16;

static void placeQueen(int n, int row, int positions[kMaxN],
                       bool usedColumn[kMaxN], bool usedDiagonal1[kMaxN * 2],
                       bool usedDiagonal2[kMaxN * 2],
                       std::vector<std::vector<int>>& solutions) {
  if (row == n) {
    solutions.emplace_back(positions, positions + n);
    return;
  }

  for (int col = 0; col < n; ++col) {
    const int idx1 = row - col + n;
    const int idx2 = row + col;
    if (usedColumn[col] || usedDiagonal1[idx1] || usedDiagonal2[idx2]) {
      continue;
    }

    positions[row] = col;
    usedColumn[col] = true;
    usedDiagonal1[idx1] = true;
    usedDiagonal2[idx2] = true;

    placeQueen(n, row + 1, positions, usedColumn, usedDiagonal1, usedDiagonal2,
               solutions);

    usedColumn[col] = false;
    usedDiagonal1[idx1] = false;
    usedDiagonal2[idx2] = false;
  }
}

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
  if (n <= 0 || n > 12) return {};

  constexpr unsigned int kSolutionCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  std::vector<std::vector<int>> solutions;
  solutions.reserve(kSolutionCounts[n]);

  int positions[kMaxN]{};
  bool usedColumn[kMaxN]{};
  bool usedDiagonal1[kMaxN * 2]{};
  bool usedDiagonal2[kMaxN * 2]{};

  placeQueen(n, 0, positions, usedColumn, usedDiagonal1, usedDiagonal2,
             solutions);
  return solutions;
}