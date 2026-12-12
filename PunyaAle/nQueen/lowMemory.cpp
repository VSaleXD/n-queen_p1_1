#include <vector>

static int place(int n, int row, unsigned int cols, unsigned int diagL,
                 unsigned int diagR, int pos[12],
                 std::vector<std::vector<int>>* ans) {
  if (row == n) {
    if (ans != nullptr) ans->emplace_back(pos, pos + n);
    return 1;
  }
  int count = 0;
  unsigned int avail = ((1U << n) - 1U) & ~(cols | diagL | diagR);
  while (avail != 0U) {
    const unsigned int bit = avail & (0U - avail);
    avail ^= bit;
    pos[row] = __builtin_ctz(bit);
    count += place(n, row + 1, cols | bit, (diagL | bit) << 1,
                   (diagR | bit) >> 1, pos, ans);
  }
  return count;
}

std::vector<std::vector<int>> solveNQueens(int n) {
  std::vector<std::vector<int>> ans;
  if (n <= 0 || n > 12) return ans;
  int pos[12];
  const int total = place(n, 0, 0U, 0U, 0U, pos, nullptr);
  if (total == 0) return ans;
  ans.reserve(total);
  place(n, 0, 0U, 0U, 0U, pos, &ans);
  return ans;
}