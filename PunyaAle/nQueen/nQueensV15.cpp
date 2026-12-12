#include "nqueens.h"

#include <vector>

namespace {

template <int N>
static std::vector<std::vector<int>> solveFixed() {
  constexpr unsigned int kSolutionCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  constexpr int half = N / 2;
  constexpr unsigned int full = (1U << N) - 1U;

  std::vector<std::vector<int>> solutions;
  solutions.reserve(kSolutionCounts[N]);
  unsigned int avail[N];
  unsigned int cols[N];
  unsigned int d1[N];
  unsigned int d2[N];
  int pos[N]{};

  for (int col0 = 0; col0 < half; ++col0) {
    const unsigned int firstBit = 1U << col0;
    pos[0] = col0;

    cols[1] = firstBit;
    d1[1] = (firstBit << 1) & full;
    d2[1] = firstBit >> 1;
    avail[1] = full & ~(cols[1] | d1[1] | d2[1]);

    const int startRow = 1;
    int r = startRow;
    while (r >= startRow) {
      if (avail[r] == 0U) {
        --r;
        continue;
      }

      const unsigned int bit = avail[r] & (0U - avail[r]);
      avail[r] ^= bit;
      pos[r] = __builtin_ctz(bit);

      if (r == N - 1) {
        solutions.emplace_back(pos, pos + N);
        solutions.emplace_back(N);
        int* reflected = solutions.back().data();
        for (int i = 0; i < N; ++i) {
          reflected[i] = (N - 1) - pos[i];
        }
        continue;
      }

      const unsigned int nc = cols[r] | bit;
      const unsigned int nd1 = ((d1[r] | bit) << 1) & full;
      const unsigned int nd2 = (d2[r] | bit) >> 1;
      const unsigned int nextAvail = full & ~(nc | nd1 | nd2);
      if (nextAvail != 0U) {
        ++r;
        cols[r] = nc;
        d1[r] = nd1;
        d2[r] = nd2;
        avail[r] = nextAvail;
      }
    }
  }

  if constexpr (N % 2 != 0) {
    const unsigned int firstBit = 1U << half;
    const unsigned int firstD1 = (firstBit << 1) & full;
    const unsigned int firstD2 = firstBit >> 1;
    const unsigned int row1Avail =
        full & ~(firstBit | firstD1 | firstD2);
    pos[0] = half;

    for (int col1 = 0; col1 < half; ++col1) {
      const unsigned int secondBit = 1U << col1;
      if ((row1Avail & secondBit) == 0U) continue;

      pos[1] = col1;
      cols[2] = firstBit | secondBit;
      d1[2] = ((firstD1 | secondBit) << 1) & full;
      d2[2] = (firstD2 | secondBit) >> 1;
      avail[2] = full & ~(cols[2] | d1[2] | d2[2]);

      const int startRow = 2;
      int r = startRow;
      while (r >= startRow) {
        if (avail[r] == 0U) {
          --r;
          continue;
        }

        const unsigned int bit = avail[r] & (0U - avail[r]);
        avail[r] ^= bit;
        pos[r] = __builtin_ctz(bit);

        if (r == N - 1) {
          solutions.emplace_back(pos, pos + N);
          solutions.emplace_back(N);
          int* reflected = solutions.back().data();
          for (int i = 0; i < N; ++i) {
            reflected[i] = (N - 1) - pos[i];
          }
          continue;
        }

        const unsigned int nc = cols[r] | bit;
        const unsigned int nd1 = ((d1[r] | bit) << 1) & full;
        const unsigned int nd2 = (d2[r] | bit) >> 1;
        const unsigned int nextAvail = full & ~(nc | nd1 | nd2);
        if (nextAvail != 0U) {
          ++r;
          cols[r] = nc;
          d1[r] = nd1;
          d2[r] = nd2;
          avail[r] = nextAvail;
        }
      }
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
