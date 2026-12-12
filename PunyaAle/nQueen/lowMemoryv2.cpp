#include "nqueens.h"

#include <vector>

static int place(int n, int row, unsigned int cols, unsigned int diagL,
                 unsigned int diagR, unsigned long long state,
                 std::vector<std::vector<int>>* ans) {
  if (row == n) {
    if (ans != nullptr) {
      ans->emplace_back(n);
      int* d = ans->back().data();
      for (int r = 0; r < n; ++r) d[r] = static_cast<int>((state >> (4 * r)) & 15U);
    }
    return 1;
  }
  int count = 0;
  unsigned int avail = ((1U << n) - 1U) & ~(cols | diagL | diagR);
  while (avail != 0U) {
    const unsigned int bit = avail & (0U - avail);
    avail ^= bit;
    count += place(n, row + 1, cols | bit, (diagL | bit) << 1,
                   (diagR | bit) >> 1,
                   state | (static_cast<unsigned long long>(__builtin_ctz(bit))
                            << (4 * row)),
                   ans);
  }
  return count;
}

std::vector<std::vector<int>> solveNQueens(int n) {
  std::vector<std::vector<int>> ans;
  if (n <= 0 || n > 12) return ans;
  const int total = place(n, 0, 0U, 0U, 0U, 0ULL, nullptr);
  if (total == 0) return ans;
  ans.reserve(total);
  place(n, 0, 0U, 0U, 0U, 0ULL, &ans);
  return ans;
}