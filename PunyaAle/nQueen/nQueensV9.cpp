#include "nqueens.h"

#include <cstdint>
#include <vector>

namespace {

[[gnu::always_inline]] inline void writeBoard(int n, const int src[12],
                                              int* dst) {
  for (int i = 0; i < n; ++i) {
    dst[i] = src[i];
  }
}

[[gnu::hot]] static void solveMirror(
    int n, int row, std::uint32_t colMask, std::uint32_t diag1Mask,
    std::uint32_t diag2Mask, std::uint32_t full, int pos[12],
    int mirrorPos[12], std::size_t& idx,
    std::vector<std::vector<int>>& res) {
  std::uint32_t available = full & ~(colMask | diag1Mask | diag2Mask);
  if (available == 0) return;

  // Leaf unrolling 2 baris terakhir tanpa menyentuh alokasi vector
  if (row == n - 2) {
    while (available) {
      const std::uint32_t b1 = available & (0U - available);
      available ^= b1;

      const std::uint32_t nextCols = colMask | b1;
      const std::uint32_t nextD1 = ((diag1Mask | b1) << 1) & full;
      const std::uint32_t nextD2 = (diag2Mask | b1) >> 1;
      const std::uint32_t lastAvail = full & ~(nextCols | nextD1 | nextD2);

      if (lastAvail) {
        const int c1 = __builtin_ctz(b1);
        const int c2 = __builtin_ctz(lastAvail);
        pos[row] = c1;
        pos[row + 1] = c2;
        mirrorPos[row] = n - 1 - c1;
        mirrorPos[row + 1] = n - 1 - c2;

        writeBoard(n, pos, res[idx++].data());
        writeBoard(n, mirrorPos, res[idx++].data());
      }
    }
    return;
  }

  while (available) {
    const std::uint32_t p = available & (0U - available);
    available ^= p;

    const int col = __builtin_ctz(p);
    pos[row] = col;
    mirrorPos[row] = n - 1 - col;

    solveMirror(n, row + 1, colMask | p, ((diag1Mask | p) << 1) & full,
                (diag2Mask | p) >> 1, full, pos, mirrorPos, idx, res);
  }
}

[[gnu::hot]] static void solveSingle(
    int n, int row, std::uint32_t colMask, std::uint32_t diag1Mask,
    std::uint32_t diag2Mask, std::uint32_t full, int pos[12],
    std::size_t& idx, std::vector<std::vector<int>>& res) {
  std::uint32_t available = full & ~(colMask | diag1Mask | diag2Mask);
  if (available == 0) return;

  if (row == n - 2) {
    while (available) {
      const std::uint32_t b1 = available & (0U - available);
      available ^= b1;

      const std::uint32_t nextCols = colMask | b1;
      const std::uint32_t nextD1 = ((diag1Mask | b1) << 1) & full;
      const std::uint32_t nextD2 = (diag2Mask | b1) >> 1;
      const std::uint32_t lastAvail = full & ~(nextCols | nextD1 | nextD2);

      if (lastAvail) {
        pos[row] = __builtin_ctz(b1);
        pos[row + 1] = __builtin_ctz(lastAvail);
        writeBoard(n, pos, res[idx++].data());
      }
    }
    return;
  }

  while (available) {
    const std::uint32_t p = available & (0U - available);
    available ^= p;

    pos[row] = __builtin_ctz(p);
    solveSingle(n, row + 1, colMask | p, ((diag1Mask | p) << 1) & full,
                (diag2Mask | p) >> 1, full, pos, idx, res);
  }
}

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
  if (n <= 0 || n > 12) return {};
  if (n == 1) return {{0}};

  constexpr std::size_t kCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  const std::size_t total = kCounts[n];
  if (total == 0) return {};

  // Alokasi seluruh blok memori output sekaligus di awal (nol alokasi saat DFS)
  std::vector<std::vector<int>> res(total, std::vector<int>(n));
  std::size_t idx = 0;

  int pos[12]{};
  int mirrorPos[12]{};
  const std::uint32_t full = (1U << n) - 1U;
  const int half = n / 2;

  for (int col = 0; col < half; ++col) {
    const std::uint32_t p = 1U << col;
    pos[0] = col;
    mirrorPos[0] = n - 1 - col;
    solveMirror(n, 1, p, (p << 1) & full, p >> 1, full, pos, mirrorPos, idx,
                res);
  }

  if (n % 2 != 0) {
    const std::uint32_t p = 1U << half;
    pos[0] = half;
    solveSingle(n, 1, p, (p << 1) & full, p >> 1, full, pos, idx, res);
  }

  return res;
}