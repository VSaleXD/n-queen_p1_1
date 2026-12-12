#include "nqueens.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace {

using Boards = std::vector<std::vector<std::pair<int, int>>>;

static int findRoot(int parent[144], int cell) {
  int root = cell;
  while (parent[root] != root) root = parent[root];
  while (parent[cell] != cell) {
    const int next = parent[cell];
    parent[cell] = root;
    cell = next;
  }
  return root;
}

static void unite(int parent[144], int first, int second) {
  const int rootFirst = findRoot(parent, first);
  const int rootSecond = findRoot(parent, second);
  if (rootFirst != rootSecond) parent[rootSecond] = rootFirst;
}

static int dynamicComponentBound(int cellTotal,
                                 const unsigned long long available[3],
                                 const int localSeg[144][4]) {
  int parent[144];
  int first[4][144];
  int counts[144][4]{};
  bool seen[4][144]{};

  for (int direction = 0; direction < 4; ++direction)
    for (int segment = 0; segment < 144; ++segment)
      first[direction][segment] = -1;

  for (int cell = 0; cell < cellTotal; ++cell) {
    const bool active =
        (available[cell >> 6] & (1ULL << (cell & 63))) != 0ULL;
    parent[cell] = active ? cell : -1;
    if (!active) continue;

    for (int direction = 0; direction < 4; ++direction) {
      const int segment = localSeg[cell][direction];
      if (first[direction][segment] < 0) {
        first[direction][segment] = cell;
      } else {
        unite(parent, first[direction][segment], cell);
      }
    }
  }

  int upperBound = 0;
  for (int cell = 0; cell < cellTotal; ++cell) {
    if (parent[cell] < 0) continue;
    const int root = findRoot(parent, cell);
    for (int direction = 0; direction < 4; ++direction) {
      const int segment = localSeg[cell][direction];
      if (!seen[direction][segment]) {
        seen[direction][segment] = true;
        ++counts[root][direction];
      }
    }
  }

  for (int cell = 0; cell < cellTotal; ++cell) {
    if (parent[cell] != cell) continue;
    int componentBound = counts[cell][0];
    for (int direction = 1; direction < 4; ++direction)
      if (counts[cell][direction] < componentBound)
        componentBound = counts[cell][direction];
    upperBound += componentBound;
  }

  return upperBound;
}

template <int N, int Row>
static void backtrackOpen(unsigned int columns, unsigned int diagonalLeft,
                          unsigned int diagonalRight, int pos[12],
                          Boards& boards) {
  constexpr unsigned int full = (1U << N) - 1U;
  if constexpr (Row == N) {
    std::vector<std::pair<int, int>> board;
    board.reserve(N);
    for (int r = 0; r < N; ++r) board.emplace_back(r, pos[r]);
    boards.push_back(std::move(board));

    std::vector<std::pair<int, int>> reflected;
    reflected.reserve(N);
    for (int r = 0; r < N; ++r) reflected.emplace_back(r, N - 1 - pos[r]);
    boards.push_back(std::move(reflected));
  } else {
    unsigned int available = full & ~(columns | diagonalLeft | diagonalRight);
    while (available != 0U) {
      const unsigned int bit = available & (0U - available);
      available ^= bit;
      pos[Row] = __builtin_ctz(bit);
      backtrackOpen<N, Row + 1>(columns | bit, ((diagonalLeft | bit) << 1) & full,
                                (diagonalRight | bit) >> 1, pos, boards);
    }
  }
}

template <int N>
static Boards solveOpenN() {
  constexpr int solutionCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  constexpr unsigned int full = (1U << N) - 1U;
  constexpr int half = N / 2;
  Boards boards;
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
    const unsigned int available = full & ~(bit | diagonalLeft | diagonalRight);
    for (int col = 0; col < half; ++col) {
      const unsigned int rowBit = 1U << col;
      if ((available & rowBit) == 0U) continue;
      pos[1] = col;
      backtrackOpen<N, 2>(bit | rowBit, ((diagonalLeft | rowBit) << 1) & full,
                          (diagonalRight | rowBit) >> 1, pos, boards);
    }
  }
  return boards;
}

static Boards solveOpen(int n) {
  switch (n) {
    case 4: return solveOpenN<4>();
    case 5: return solveOpenN<5>();
    case 6: return solveOpenN<6>();
    case 7: return solveOpenN<7>();
    case 8: return solveOpenN<8>();
    case 9: return solveOpenN<9>();
    case 10: return solveOpenN<10>();
    case 11: return solveOpenN<11>();
    default: return solveOpenN<12>();
  }
}

template <int W>
static void searchComponent(
    int cellTotal, const int compCells[144], int nH, int nV, int nD1, int nD2,
    const unsigned long long hMask[144][3],
    const unsigned long long vMask[144][3],
    const unsigned long long d1Mask[144][3],
    const unsigned long long d2Mask[144][3],
    const unsigned long long attack[144][3], const int localSeg[144][4],
    int path[144], int& best,
    std::vector<int>& solutions, size_t base, long long& nodes,
    std::vector<unsigned long long>& tabKey, std::vector<short>& tabUb) {
  unsigned long long avail[146][3];
  unsigned long long cand[146][3];
  int branchSeg[146];
  bool allowSkip[146];
  bool took[146];
  // Tabel transposisi: himpunan sel sisa -> batas atas nilai optimum.
  bool storeOn[146];
  unsigned storeIdx[146];
  size_t entrySize[146];
  int entryBest[146];
  constexpr unsigned kTableSize = 16384u;
  constexpr long long kTableThreshold = 3000;
  unsigned tabMask = tabUb.empty() ? 0u : static_cast<unsigned>(tabUb.size() - 1);
  long long localNodes = 0;

  for (int w = 0; w < W; ++w) {
    const int lo = w * 64;
    const int cnt = cellTotal - lo;
    avail[0][w] = cnt >= 64 ? ~0ULL : (cnt <= 0 ? 0ULL : ((1ULL << cnt) - 1ULL));
  }

  int level = 0;
  int placed = 0;
  bool descend = true;

  for (;;) {
    if (descend) {
      ++nodes;
      storeOn[level] = false;
      if (tabMask == 0 && ++localNodes == kTableThreshold) {
        tabKey.assign(3u * kTableSize, 0ULL);
        tabUb.assign(kTableSize, static_cast<short>(-1));
        tabMask = kTableSize - 1u;
      }
      const unsigned long long* a = avail[level];
      bool alive = true;
      int aliveH = 0;
      int minRem = 1 << 20;
      int minSeg = -1;
      int forcedSeg = -1;
      for (int h = 0; h < nH; ++h) {
        int rem = 0;
        for (int w = 0; w < W; ++w)
          rem += __builtin_popcountll(a[w] & hMask[h][w]);
        if (rem != 0) {
          ++aliveH;
          if (rem < minRem) { minRem = rem; minSeg = h; }
          if (rem == 1 && forcedSeg < 0) forcedSeg = h;
        }
      }
      if (placed + aliveH < best) {
        alive = false;
      } else if (aliveH == 0) {
        if (placed > best) {
          best = placed;
          solutions.resize(base);
        }
        if (placed == best && placed > 0)
          solutions.insert(solutions.end(), path, path + placed);
        alive = false;
      } else {
        unsigned tIdx = 0;
        bool tableCut = false;
        if (tabMask != 0) {
          const unsigned long long k0 = a[0];
          const unsigned long long k1 = W > 1 ? a[1] : 0ULL;
          const unsigned long long k2 = W > 2 ? a[2] : 0ULL;
          unsigned long long hsh = k0 * 0x9E3779B97F4A7C15ULL ^
                                   k1 * 0xC2B2AE3D27D4EB4FULL ^
                                   k2 * 0x165667B19E3779F9ULL;
          hsh ^= hsh >> 29;
          tIdx = static_cast<unsigned>(hsh) & tabMask;
          if (tabUb[tIdx] >= 0 && tabKey[3u * tIdx] == k0 &&
              tabKey[3u * tIdx + 1] == k1 && tabKey[3u * tIdx + 2] == k2) {
            if (placed + tabUb[tIdx] < best) tableCut = true;
          }
        }
        if (tableCut) {
          alive = false;
        } else {
        int aliveV = 0;
        for (int v = 0; v < nV; ++v) {
          unsigned long long any = 0ULL;
          for (int w = 0; w < W; ++w) any |= a[w] & vMask[v][w];
          aliveV += any != 0ULL;
        }
        int aliveD1 = 0;
        for (int d = 0; d < nD1; ++d) {
          unsigned long long any = 0ULL;
          for (int w = 0; w < W; ++w) any |= a[w] & d1Mask[d][w];
          aliveD1 += any != 0ULL;
        }
        int aliveD2 = 0;
        for (int d = 0; d < nD2; ++d) {
          unsigned long long any = 0ULL;
          for (int w = 0; w < W; ++w) any |= a[w] & d2Mask[d][w];
          aliveD2 += any != 0ULL;
        }
        int bound = aliveH;
        if (aliveV < bound) bound = aliveV;
        if (aliveD1 < bound) bound = aliveD1;
        if (aliveD2 < bound) bound = aliveD2;
        // Amortize the connectivity scan by checking once per 16 placements.
        if (level >= 16 && (level & 15) == 0) {
          const int splitBound = dynamicComponentBound(
              cellTotal, a, localSeg);
          if (splitBound < bound) bound = splitBound;
        }
        if (placed + bound < best) {
          alive = false;
        } else {
          int seg;
          if (placed + aliveH == best && forcedSeg >= 0) {
            seg = forcedSeg;
            allowSkip[level] = false;
          } else {
            seg = minSeg;
            allowSkip[level] = true;
          }
          branchSeg[level] = seg;
          for (int w = 0; w < W; ++w) cand[level][w] = a[w] & hMask[seg][w];
          if (tabMask != 0) {
            storeOn[level] = true;
            storeIdx[level] = tIdx;
            entrySize[level] = solutions.size();
            entryBest[level] = best;
          }
        }
        }
      }
      if (!alive) descend = false;
    }

    if (!descend) {
      if (level == 0) break;
      --level;
      if (took[level]) --placed;
    }

    int c = -1;
    for (int w = 0; w < W; ++w) {
      if (cand[level][w] != 0ULL) {
        c = w * 64 + __builtin_ctzll(cand[level][w]);
        cand[level][w] &= cand[level][w] - 1ULL;
        break;
      }
    }
    if (c >= 0) {
      for (int w = 0; w < W; ++w)
        avail[level + 1][w] = avail[level][w] & ~attack[c][w];
      path[placed++] = compCells[c];
      took[level] = true;
      ++level;
      descend = true;
      continue;
    }
    if (allowSkip[level]) {
      allowSkip[level] = false;
      const int seg = branchSeg[level];
      for (int w = 0; w < W; ++w)
        avail[level + 1][w] = avail[level][w] & ~hMask[seg][w];
      took[level] = false;
      ++level;
      descend = true;
      continue;
    }
    if (storeOn[level]) {
      storeOn[level] = false;
      if (best == entryBest[level]) {
        const bool found = solutions.size() != entrySize[level];
        const int ub = best - placed - (found ? 0 : 1);
        if (ub >= 0) {
          const unsigned idx = storeIdx[level];
          const unsigned long long* a = avail[level];
          const unsigned long long k0 = a[0];
          const unsigned long long k1 = W > 1 ? a[1] : 0ULL;
          const unsigned long long k2 = W > 2 ? a[2] : 0ULL;
          if (tabUb[idx] >= 0 && tabKey[3u * idx] == k0 &&
              tabKey[3u * idx + 1] == k1 && tabKey[3u * idx + 2] == k2) {
            if (ub < tabUb[idx]) tabUb[idx] = static_cast<short>(ub);
          } else {
            tabKey[3u * idx] = k0;
            tabKey[3u * idx + 1] = k1;
            tabKey[3u * idx + 2] = k2;
            tabUb[idx] = static_cast<short>(ub);
          }
        }
      }
    }
    descend = false;
  }
}

static Boards solveWithWalls(
    const int cellRows[144], const int cellCols[144],
    const int cellSegments[144][4], int componentCount,
    const int compStart[145], const int compCellsFlat[144],
    long long& nodes) {
  int idOf[4][144];
  for (int d = 0; d < 4; ++d)
    for (int i = 0; i < 144; ++i) idOf[d][i] = -1;

  unsigned long long segMask[4][144][3];
  unsigned long long attack[144][3];

  std::vector<unsigned long long> tabKey;
  std::vector<short> tabUb;
  std::vector<int> solutions;
  size_t componentOffset[144];
  size_t componentSolutionCount[144];
  int componentBest[144];
  int path[144];

  for (int component = 0; component < componentCount; ++component) {
    const int* cells = compCellsFlat + compStart[component];
    const int k = compStart[component + 1] - compStart[component];
    int segCount[4] = {0, 0, 0, 0};
    int localSeg[144][4];

    for (int li = 0; li < k; ++li) {
      const int cell = cells[li];
      for (int d = 0; d < 4; ++d) {
        const int seg = cellSegments[cell][d];
        int id = idOf[d][seg];
        if (id < 0) {
          id = idOf[d][seg] = segCount[d]++;
          segMask[d][id][0] = segMask[d][id][1] = segMask[d][id][2] = 0ULL;
        }
        segMask[d][id][li >> 6] |= 1ULL << (li & 63);
        localSeg[li][d] = id;
      }
    }
    for (int li = 0; li < k; ++li) {
      for (int w = 0; w < 3; ++w) {
        attack[li][w] = segMask[0][localSeg[li][0]][w] |
                        segMask[1][localSeg[li][1]][w] |
                        segMask[2][localSeg[li][2]][w] |
                        segMask[3][localSeg[li][3]][w];
      }
    }

    const size_t base = solutions.size();
    const int words = (k + 63) >> 6;
    int best = segCount[0];
    for (int d = 1; d < 4; ++d)
      if (segCount[d] < best) best = segCount[d];
    tabKey.clear();
    tabUb.clear();
    for (;; --best) {
      solutions.resize(base);
      int searchBest = best;
      if (words == 1)
        searchComponent<1>(k, cells, segCount[0], segCount[1], segCount[2],
                           segCount[3], segMask[0], segMask[1], segMask[2],
                           segMask[3], attack, localSeg, path, searchBest,
                           solutions, base, nodes, tabKey, tabUb);
      else if (words == 2)
        searchComponent<2>(k, cells, segCount[0], segCount[1], segCount[2],
                           segCount[3], segMask[0], segMask[1], segMask[2],
                           segMask[3], attack, localSeg, path, searchBest,
                           solutions, base, nodes, tabKey, tabUb);
      else
        searchComponent<3>(k, cells, segCount[0], segCount[1], segCount[2],
                           segCount[3], segMask[0], segMask[1], segMask[2],
                           segMask[3], attack, localSeg, path, searchBest,
                           solutions, base, nodes, tabKey, tabUb);
      if (solutions.size() > base || best <= 1) break;
    }

    componentOffset[component] = base;
    componentBest[component] = best;
    componentSolutionCount[component] =
        best > 0 ? (solutions.size() - base) / static_cast<size_t>(best) : 0;
  }

  size_t prefix[145];
  size_t total = 1;
  int totalCells = 0;
  for (int k = 0; k < componentCount; ++k) {
    prefix[k] = total;
    total *= componentSolutionCount[k];
    totalCells += componentBest[k];
  }

  Boards boards;
  boards.reserve(total);
  int selected[144];
  for (size_t index = 0; index < total; ++index) {
    size_t g = index;
    for (int k = componentCount - 1; k >= 0; --k) {
      const size_t count = componentSolutionCount[k];
      if (count == 1 || g < prefix[k]) {
        selected[k] = 0;
      } else {
        const size_t t = g - prefix[k];
        selected[k] = static_cast<int>(t % (count - 1)) + 1;
        g = t / (count - 1);
      }
    }
    std::vector<std::pair<int, int>> board;
    board.reserve(totalCells);
    for (int k = 0; k < componentCount; ++k) {
      const int* solution =
          solutions.data() + componentOffset[k] +
          static_cast<size_t>(selected[k]) * componentBest[k];
      for (int q = 0; q < componentBest[k]; ++q)
        board.emplace_back(cellRows[solution[q]], cellCols[solution[q]]);
    }
    boards.push_back(std::move(board));
  }
  return boards;
}

}  // namespace

std::vector<std::vector<std::pair<int, int>>> solveWalled(
    int n, const std::vector<std::string>& grid) {
  if (n < 4 || n > 12 || static_cast<int>(grid.size()) != n) return {};
  int freeCellCount = 0;
  bool hasWall = false;
  for (int row = 0; row < n; ++row) {
    if (static_cast<int>(grid[row].size()) != n) return {};
    for (int col = 0; col < n; ++col) {
      if (grid[row][col] == '.') {
        ++freeCellCount;
      } else if (grid[row][col] == 'W') {
        hasWall = true;
      } else {
        return {};
      }
    }
  }
  if (freeCellCount == 0) return {};
  if (!hasWall) return solveOpen(n);

  int cellAt[144];
  int cellRows[144];
  int cellCols[144];
  int parent[144];
  int cellCount = 0;
  for (int position = 0; position < n * n; ++position) {
    cellAt[position] = -1;
    if (grid[position / n][position % n] != '.') continue;
    cellAt[position] = cellCount;
    cellRows[cellCount] = position / n;
    cellCols[cellCount] = position % n;
    parent[cellCount] = cellCount;
    ++cellCount;
  }

  int cellSegments[144][4];
  int segmentCounts[4]{};
  const int rowStep[4] = {0, 1, 1, 1};
  const int colStep[4] = {1, 0, 1, -1};
  for (int direction = 0; direction < 4; ++direction) {
    for (int row = 0; row < n; ++row) {
      for (int col = 0; col < n; ++col) {
        if (grid[row][col] != '.') continue;
        const int previousRow = row - rowStep[direction];
        const int previousCol = col - colStep[direction];
        if (previousRow >= 0 && previousRow < n && previousCol >= 0 &&
            previousCol < n && grid[previousRow][previousCol] == '.') {
          continue;
        }
        const int segment = segmentCounts[direction]++;
        int currentRow = row;
        int currentCol = col;
        int previousCell = -1;
        while (currentRow >= 0 && currentRow < n && currentCol >= 0 &&
               currentCol < n && grid[currentRow][currentCol] == '.') {
          const int cell = cellAt[currentRow * n + currentCol];
          cellSegments[cell][direction] = segment;
          if (previousCell >= 0) unite(parent, previousCell, cell);
          previousCell = cell;
          currentRow += rowStep[direction];
          currentCol += colStep[direction];
        }
      }
    }
  }

  // Komponen dalam format CSR 1D.
  int rootToComponent[144];
  int componentOf[144];
  int compStart[145]{};
  int compCellsFlat[144];
  int fillPos[144];
  for (int i = 0; i < 144; ++i) rootToComponent[i] = -1;
  int componentCount = 0;
  for (int cell = 0; cell < cellCount; ++cell) {
    const int root = findRoot(parent, cell);
    if (rootToComponent[root] == -1) rootToComponent[root] = componentCount++;
    componentOf[cell] = rootToComponent[root];
    ++compStart[componentOf[cell] + 1];
  }
  for (int c = 0; c < componentCount; ++c) {
    compStart[c + 1] += compStart[c];
    fillPos[c] = compStart[c];
  }
  for (int cell = 0; cell < cellCount; ++cell)
    compCellsFlat[fillPos[componentOf[cell]]++] = cell;

  long long nodes = 0;
  return solveWithWalls(cellRows, cellCols, cellSegments, componentCount,
                        compStart, compCellsFlat, nodes);
}