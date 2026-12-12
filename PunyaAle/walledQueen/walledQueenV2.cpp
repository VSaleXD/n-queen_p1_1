#include "nqueens.h"

#include <vector>
#include <utility>

namespace {

template <int N, int Row>
static void backtrackOpen(unsigned int columns, unsigned int diagonalLeft,
                          unsigned int diagonalRight, int pos[12],
                          std::vector<std::vector<std::pair<int, int>>>& boards) {
  constexpr unsigned int full = (1U << N) - 1U;
  constexpr int last = N - 1;

  if constexpr (Row == N) {
    boards.emplace_back();
    boards.back().reserve(N);
    for (int r = 0; r < N; ++r) boards.back().emplace_back(r, pos[r]);

    for (int r = 0; r < N; ++r) pos[r] = last - pos[r];
    boards.emplace_back();
    boards.back().reserve(N);
    for (int r = 0; r < N; ++r) boards.back().emplace_back(r, pos[r]);
    for (int r = 0; r < N; ++r) pos[r] = last - pos[r];
    return;
  } else {
    unsigned int available =
        full & ~(columns | diagonalLeft | diagonalRight);
    while (available != 0U) {
      const unsigned int bit = available & (0U - available);
      available ^= bit;
      pos[Row] = __builtin_ctz(bit);
      backtrackOpen<N, Row + 1>(
          columns | bit, ((diagonalLeft | bit) << 1) & full,
          (diagonalRight | bit) >> 1, pos, boards);
    }
  }
}

template <int N>
static std::vector<std::vector<std::pair<int, int>>> solveOpen() {
  constexpr unsigned int solutionCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  constexpr int half = N / 2;
  constexpr unsigned int full = (1U << N) - 1U;
  std::vector<std::vector<std::pair<int, int>>> boards;
  boards.reserve(solutionCounts[N]);
  int pos[12]{};

  for (int col = 0; col < half; ++col) {
    const unsigned int bit = 1U << col;
    pos[0] = col;
    backtrackOpen<N, 1>(bit, (bit << 1) & full, bit >> 1, pos, boards);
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
      backtrackOpen<N, 2>(
          bit | rowBit, ((diagonalLeft | rowBit) << 1) & full,
          (diagonalRight | rowBit) >> 1, pos, boards);
    }
  }

  return boards;
}

static void searchWallSegments(
    int n, unsigned int full, int row, int segmentIndex, unsigned int columns,
    unsigned int diagonalLeft, unsigned int diagonalRight,
    unsigned int rowQueens, int placed, const unsigned int wallMask[12],
    const unsigned int segmentMasks[12][12], const int segmentCounts[12],
    const int remainingSegments[13][13], int& best, bool collect,
    std::vector<std::vector<std::pair<int, int>>>& boards,
    std::pair<int, int> path[144]) {
  if (placed + remainingSegments[row][segmentIndex] < best) return;

  if (row == n) {
    if (collect) {
      if (placed == best) {
        std::vector<std::pair<int, int>> board;
        board.reserve(placed);
        for (int i = 0; i < placed; ++i) board.push_back(path[i]);
        boards.push_back(std::move(board));
      }
    } else if (placed > best) {
      best = placed;
    }
    return;
  }

  if (segmentIndex == segmentCounts[row]) {
    if (row + 1 == n) {
      searchWallSegments(n, full, n, 0, 0U, 0U, 0U, 0U, placed, wallMask,
                         segmentMasks, segmentCounts, remainingSegments, best,
                         collect, boards, path);
    } else {
      const unsigned int nextWallMask = wallMask[row + 1];
      const unsigned int nextColumns =
          (columns | rowQueens) & ~nextWallMask;
      const unsigned int nextDiagonalLeft =
          (((diagonalLeft | rowQueens) << 1) & full) &
          ~nextWallMask;
      const unsigned int nextDiagonalRight =
          ((diagonalRight | rowQueens) >> 1) & ~nextWallMask;
      searchWallSegments(
          n, full, row + 1, 0, nextColumns, nextDiagonalLeft,
          nextDiagonalRight, 0U, placed, wallMask, segmentMasks,
          segmentCounts, remainingSegments, best, collect, boards, path);
    }
    return;
  }

  unsigned int available =
      segmentMasks[row][segmentIndex] &
      ~(columns | diagonalLeft | diagonalRight | rowQueens);
  while (available != 0U) {
    const unsigned int bit = available & (0U - available);
    available ^= bit;
    const int col = __builtin_ctz(bit);
    path[placed] = {row, col};
    searchWallSegments(
        n, full, row, segmentIndex + 1, columns, diagonalLeft, diagonalRight,
        rowQueens | bit, placed + 1, wallMask, segmentMasks, segmentCounts,
        remainingSegments, best, collect, boards, path);
  }

  searchWallSegments(n, full, row, segmentIndex + 1, columns, diagonalLeft,
                     diagonalRight, rowQueens, placed, wallMask, segmentMasks,
                     segmentCounts, remainingSegments, best, collect, boards,
                     path);
}

template <int N>
static std::vector<std::vector<std::pair<int, int>>> solveFixedWalls(
    const std::vector<std::string>& grid) {
  constexpr unsigned int full = (1U << N) - 1U;
  unsigned int wallMask[12]{};
  unsigned int segmentMasks[12][12]{};
  int segmentCounts[12]{};
  int remainingSegments[13][13]{};
  std::pair<int, int> path[144]{};

  for (int row = 0; row < N; ++row) {
    int col = 0;
    while (col < N) {
      if (grid[row][col] == 'W') {
        wallMask[row] |= 1U << col;
        ++col;
        continue;
      }

      unsigned int segment = 0U;
      while (col < N && grid[row][col] != 'W') {
        segment |= 1U << col;
        ++col;
      }
      segmentMasks[row][segmentCounts[row]++] = segment;
    }
  }

  for (int row = N - 1; row >= 0; --row) {
    for (int segment = 0; segment <= segmentCounts[row]; ++segment) {
      remainingSegments[row][segment] =
          remainingSegments[row + 1][0] + segmentCounts[row] - segment;
    }
  }

  std::vector<std::vector<std::pair<int, int>>> boards;
  int best = 0;
  searchWallSegments(N, full, 0, 0, 0U, 0U, 0U, 0U, 0, wallMask,
                     segmentMasks, segmentCounts, remainingSegments, best,
                     false, boards, path);
  searchWallSegments(N, full, 0, 0, 0U, 0U, 0U, 0U, 0, wallMask,
                     segmentMasks, segmentCounts, remainingSegments, best,
                     true, boards, path);
  return boards;
}

}  // namespace

std::vector<std::vector<std::pair<int, int>>> solveWalled(
    int n, const std::vector<std::string>& grid) {
  if (n < 4 || n > 12 || static_cast<int>(grid.size()) != n) return {};
  for (const std::string& row : grid) {
    if (static_cast<int>(row.size()) != n) return {};
    for (char cell : row) {
      if (cell != '.' && cell != 'W') return {};
    }
  }

  bool hasWall = false;
  bool hasFreeCell = false;
  for (const std::string& row : grid) {
    if (row.find('W') != std::string::npos) hasWall = true;
    if (row.find('.') != std::string::npos) hasFreeCell = true;
  }

  if (!hasFreeCell) return {};

  if (!hasWall) {
    switch (n) {
      case 4: return solveOpen<4>();
      case 5: return solveOpen<5>();
      case 6: return solveOpen<6>();
      case 7: return solveOpen<7>();
      case 8: return solveOpen<8>();
      case 9: return solveOpen<9>();
      case 10: return solveOpen<10>();
      case 11: return solveOpen<11>();
      case 12: return solveOpen<12>();
      default: return {};
    }
  }

  switch (n) {
    case 4: return solveFixedWalls<4>(grid);
    case 5: return solveFixedWalls<5>(grid);
    case 6: return solveFixedWalls<6>(grid);
    case 7: return solveFixedWalls<7>(grid);
    case 8: return solveFixedWalls<8>(grid);
    case 9: return solveFixedWalls<9>(grid);
    case 10: return solveFixedWalls<10>(grid);
    case 11: return solveFixedWalls<11>(grid);
    case 12: return solveFixedWalls<12>(grid);
    default: return {};
  }
}
