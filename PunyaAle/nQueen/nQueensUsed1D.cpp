#include "nqueens.h"

#include <cstddef>
#include <vector>

namespace {

static void backtrackMirror(int n, int row, bool used[64], int pos[12],
                            int mirrorPos[12],
                            std::vector<std::vector<int>>& ans,
                            std::size_t& idx) {
  if (row == n) {
    std::vector<int>& board = ans[idx++];
    std::vector<int>& reflected = ans[idx++];
    for (int r = 0; r < n; ++r) {
      board[r] = pos[r];
      reflected[r] = mirrorPos[r];
    }
    return;
  }

  for (int col = 0; col < n; ++col) {
    const int columnIndex = col;
    const int descendingIndex = 2 * n - 1 + row - col;
    const int ascendingIndex = 3 * n - 1 + row + col;
    if (used[columnIndex] || used[descendingIndex] || used[ascendingIndex])
      continue;

    used[columnIndex] = true;
    used[descendingIndex] = true;
    used[ascendingIndex] = true;
    pos[row] = col;
    mirrorPos[row] = n - 1 - col;
    backtrackMirror(n, row + 1, used, pos, mirrorPos, ans, idx);
    used[columnIndex] = false;
    used[descendingIndex] = false;
    used[ascendingIndex] = false;
  }
}

static void backtrackSingle(int n, int row, bool used[64], int pos[12],
                            std::vector<std::vector<int>>& ans,
                            std::size_t& idx) {
  if (row == n) {
    std::vector<int>& board = ans[idx++];
    for (int r = 0; r < n; ++r) board[r] = pos[r];
    return;
  }

  for (int col = 0; col < n; ++col) {
    const int columnIndex = col;
    const int descendingIndex = 2 * n - 1 + row - col;
    const int ascendingIndex = 3 * n - 1 + row + col;
    if (used[columnIndex] || used[descendingIndex] || used[ascendingIndex])
      continue;

    used[columnIndex] = true;
    used[descendingIndex] = true;
    used[ascendingIndex] = true;
    pos[row] = col;
    backtrackSingle(n, row + 1, used, pos, ans, idx);
    used[columnIndex] = false;
    used[descendingIndex] = false;
    used[ascendingIndex] = false;
  }
}

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
  if (n <= 0 || n > 12) return {};

  constexpr unsigned int kCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  std::vector<std::vector<int>> ans(kCounts[n], std::vector<int>(n));

  bool used[64]{};
  int pos[12]{};
  int mirrorPos[12]{};
  std::size_t idx = 0;

  for (int col = 0; col < n / 2; ++col) {
    const int descendingIndex = 2 * n - 1 - col;
    const int ascendingIndex = 3 * n - 1 + col;
    used[col] = true;
    used[descendingIndex] = true;
    used[ascendingIndex] = true;
    pos[0] = col;
    mirrorPos[0] = n - 1 - col;
    backtrackMirror(n, 1, used, pos, mirrorPos, ans, idx);
    used[col] = false;
    used[descendingIndex] = false;
    used[ascendingIndex] = false;
  }

  if (n % 2 != 0) {
    const int middle = n / 2;
    const int descendingIndex = 2 * n - 1 - middle;
    const int ascendingIndex = 3 * n - 1 + middle;
    used[middle] = true;
    used[descendingIndex] = true;
    used[ascendingIndex] = true;
    pos[0] = middle;
    backtrackSingle(n, 1, used, pos, ans, idx);
  }

  return ans;
}
