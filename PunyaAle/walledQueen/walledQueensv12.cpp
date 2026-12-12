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

// Kunci tabel transposisi memakai tepat W word (sel sisa), nilai 1 byte.
template <int W>
static inline unsigned hashKey(const unsigned long long* a, unsigned mask) {
  unsigned long long h = a[0] * 0x9E3779B97F4A7C15ULL;
  if (W > 1) h ^= a[1] * 0xC2B2AE3D27D4EB4FULL;
  if (W > 2) h ^= a[2] * 0x165667B19E3779F9ULL;
  h ^= h >> 29;
  return static_cast<unsigned>(h) & mask;
}

template <int W>
static inline bool keyEquals(const unsigned long long* tab, unsigned idx,
                             const unsigned long long* a) {
  for (int w = 0; w < W; ++w)
    if (tab[W * idx + w] != a[w]) return false;
  return true;
}

// Hapus sel `removed` dari himpunan sel hidup dan perbarui penghitung segmen.
template <int W>
static inline void removeCells(const unsigned long long removed[3],
                               const int localSeg[144][4],
                               unsigned char cnt[4][144], int live[4]) {
  for (int w = 0; w < W; ++w) {
    unsigned long long m = removed[w];
    while (m != 0ULL) {
      const int* seg = localSeg[w * 64 + __builtin_ctzll(m)];
      m &= m - 1ULL;
      if (--cnt[0][seg[0]] == 0) --live[0];
      if (--cnt[1][seg[1]] == 0) --live[1];
      if (--cnt[2][seg[2]] == 0) --live[2];
      if (--cnt[3][seg[3]] == 0) --live[3];
    }
  }
}

template <int W>
static inline void restoreCells(const unsigned long long removed[3],
                                const int localSeg[144][4],
                                unsigned char cnt[4][144], int live[4]) {
  for (int w = 0; w < W; ++w) {
    unsigned long long m = removed[w];
    while (m != 0ULL) {
      const int* seg = localSeg[w * 64 + __builtin_ctzll(m)];
      m &= m - 1ULL;
      if (cnt[0][seg[0]]++ == 0) ++live[0];
      if (cnt[1][seg[1]]++ == 0) ++live[1];
      if (cnt[2][seg[2]]++ == 0) ++live[2];
      if (cnt[3][seg[3]]++ == 0) ++live[3];
    }
  }
}

template <int W>
static void searchComponent(
    int cellTotal, const int compCells[144], const int segCount[4],
    const unsigned long long segMask[4][144][3],
    const unsigned long long attack[144][3], const int localSeg[144][4],
    int path[144], int& best, std::vector<int>& solutions, size_t base,
    long long& nodes, std::vector<unsigned long long>& tabKey,
    std::vector<unsigned char>& tabUb) {
  const int nH = segCount[0];
  int branchDir[146];
  unsigned long long avail[146][3];
  unsigned long long removed[146][3];
  unsigned long long prunedAt[146][3];
  unsigned long long cand[146][3];
  int branchSeg[146];
  bool allowSkip[146];
  bool took[146];
  // Penghitung sel hidup per segmen (4 arah) dan jumlah segmen hidup.
  unsigned char cnt[4][144];
  int live[4];
  // Tabel transposisi: himpunan sel sisa -> batas atas nilai optimum.
  bool storeOn[146];
  unsigned storeIdx[146];
  size_t entrySize[146];
  int entryBest[146];
  constexpr unsigned kTableSize = 4096u;
  constexpr long long kTableThreshold = 3000;
  unsigned tabMask =
      tabUb.empty() ? 0u : static_cast<unsigned>(tabUb.size() - 1);
  long long localNodes = 0;
  constexpr long long kFilterThreshold = 400;  // papan mudah tidak membayar filter
  long long filterNodes = 0;

  for (int d = 0; d < 4; ++d) {
    for (int sg = 0; sg < segCount[d]; ++sg) cnt[d][sg] = 0;
    live[d] = segCount[d];
  }
  for (int c = 0; c < cellTotal; ++c)
    for (int d = 0; d < 4; ++d) ++cnt[d][localSeg[c][d]];
  for (int w = 0; w < W; ++w) {
    const int lo = w * 64;
    const int rest = cellTotal - lo;
    avail[0][w] =
        rest >= 64 ? ~0ULL : (rest <= 0 ? 0ULL : ((1ULL << rest) - 1ULL));
  }

  int level = 0;
  int placed = 0;
  bool descend = true;

  for (;;) {
    if (descend) {
      ++nodes;
      storeOn[level] = false;
      for (int w = 0; w < W; ++w) prunedAt[level][w] = 0ULL;
      if (tabMask == 0 && ++localNodes == kTableThreshold) {
        tabKey.assign(static_cast<size_t>(W) * kTableSize, 0ULL);
        tabUb.assign(kTableSize, static_cast<unsigned char>(255));
        tabMask = kTableSize - 1u;
      }
      const unsigned long long* a = avail[level];
      bool ok = true;
      int aliveH = live[0];
      if (placed + aliveH < best) {
        ok = false;
      } else if (aliveH == 0) {
        if (placed > best) {
          best = placed;
          solutions.resize(base);
        }
        if (placed == best && placed > 0)
          solutions.insert(solutions.end(), path, path + placed);
        ok = false;
      } else {
        // Filter konsistensi per-sel: sel c tidak mungkin dipasang bila jumlah
        // segmen lain (sisa 1-3 sel) yang ikut mati melebihi kelonggaran arahnya.
        bool filtFail = false;
        if (best - placed > 0 && ++filterNodes > kFilterThreshold) {
          unsigned long long* A = avail[level];
          for (;;) {
            const int need = best - placed;
            int slack[4];
            for (int d = 0; d < 4; ++d) {
              slack[d] = live[d] - need;
              if (slack[d] < 0) filtFail = true;
            }
            if (filtFail) break;
            unsigned long long Z[W];
            for (int w = 0; w < W; ++w) Z[w] = 0ULL;
            for (int d = 0; d < 4; ++d) {
              if (slack[d] > 1) continue;
              unsigned long long one[W], two[W];
              for (int w = 0; w < W; ++w) { one[w] = 0ULL; two[w] = 0ULL; }
              for (int sg = 0; sg < segCount[d]; ++sg) {
                const int rem = cnt[d][sg];
                if (rem == 0 || rem > 3) continue;
                unsigned long long K[W];
                for (int w = 0; w < W; ++w) K[w] = A[w] & ~segMask[d][sg][w];
                for (int w0 = 0; w0 < W; ++w0) {
                  unsigned long long m = A[w0] & segMask[d][sg][w0];
                  while (m != 0ULL) {
                    const int x = w0 * 64 + __builtin_ctzll(m);
                    m &= m - 1ULL;
                    for (int w = 0; w < W; ++w) K[w] &= attack[x][w];
                  }
                }
                if (slack[d] == 0) {
                  for (int w = 0; w < W; ++w) Z[w] |= K[w];
                } else {
                  for (int w = 0; w < W; ++w) { two[w] |= one[w] & K[w]; one[w] |= K[w]; }
                }
              }
              if (slack[d] == 1) for (int w = 0; w < W; ++w) Z[w] |= two[w];
            }
            unsigned long long R[W];
            unsigned long long any = 0ULL;
            for (int w = 0; w < W; ++w) { R[w] = Z[w] & A[w]; any |= R[w]; }
            if (any == 0ULL) break;
            for (int w = 0; w < W; ++w) { A[w] &= ~R[w]; prunedAt[level][w] |= R[w]; }
            removeCells<W>(R, localSeg, cnt, live);
          }
          aliveH = live[0];
        }
        if (filtFail) {
          ok = false;
        } else {
        unsigned tIdx = 0;
        bool tableCut = false;
        if (tabMask != 0) {
          tIdx = hashKey<W>(a, tabMask);
          if (tabUb[tIdx] != 255 && keyEquals<W>(tabKey.data(), tIdx, a)) {
            if (placed + tabUb[tIdx] < best) tableCut = true;
          }
        }
        if (tableCut) {
          ok = false;
        } else {
          int bound = aliveH;
          if (live[1] < bound) bound = live[1];
          if (live[2] < bound) bound = live[2];
          if (live[3] < bound) bound = live[3];
          if (level >= 16 && (level & 15) == 0) {
            const int splitBound = dynamicComponentBound(cellTotal, a, localSeg);
            if (splitBound < bound) bound = splitBound;
          }
          if (placed + bound < best) {
            ok = false;
          } else {
            int minRem = 1 << 20;
            int minSeg = -1;
            int forcedSeg = -1;
            for (int h = 0; h < nH; ++h) {
              const int rem = cnt[0][h];
              if (rem != 0) {
                if (rem < minRem) { minRem = rem; minSeg = h; }
                if (rem == 1 && forcedSeg < 0) forcedSeg = h;
              }
            }
            // Arah "ketat": semua segmen hidupnya wajib terisi untuk mencapai best,
            // jadi tidak perlu opsi "lewati" dan cabang dipilih dari segmen dengan
            // sisa sel paling sedikit di antara arah-arah ketat.
            int pickDir = 0, pickSeg = minSeg, pickRem = minRem;
            bool tight = (placed + aliveH == best);
            for (int d = 1; d < 4; ++d) {
              if (placed + live[d] == best) {
                int mr = 1 << 20, ms = -1;
                for (int sg = 0; sg < segCount[d]; ++sg) {
                  const int rem = cnt[d][sg];
                  if (rem != 0 && rem < mr) { mr = rem; ms = sg; }
                }
                if (!tight || mr < pickRem) {
                  tight = true; pickDir = d; pickSeg = ms; pickRem = mr;
                }
              }
            }
            allowSkip[level] = !tight;
            branchDir[level] = pickDir;
            branchSeg[level] = pickSeg;
            for (int w = 0; w < W; ++w)
              cand[level][w] = a[w] & segMask[pickDir][pickSeg][w];
            if (tabMask != 0) {
              storeOn[level] = true;
              storeIdx[level] = tIdx;
              entrySize[level] = solutions.size();
              entryBest[level] = best;
            }
          }
        }
        }
      }
      if (!ok) descend = false;
    }

    if (!descend) {
      restoreCells<W>(prunedAt[level], localSeg, cnt, live);
      if (level == 0) break;
      --level;
      if (took[level]) --placed;
      restoreCells<W>(removed[level], localSeg, cnt, live);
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
      for (int w = 0; w < W; ++w) {
        removed[level][w] = avail[level][w] & attack[c][w];
        avail[level + 1][w] = avail[level][w] & ~attack[c][w];
      }
      removeCells<W>(removed[level], localSeg, cnt, live);
      path[placed++] = compCells[c];
      took[level] = true;
      ++level;
      descend = true;
      continue;
    }
    if (allowSkip[level]) {
      allowSkip[level] = false;
      const unsigned long long* sm = segMask[branchDir[level]][branchSeg[level]];
      for (int w = 0; w < W; ++w) {
        removed[level][w] = avail[level][w] & sm[w];
        avail[level + 1][w] = avail[level][w] & ~sm[w];
      }
      removeCells<W>(removed[level], localSeg, cnt, live);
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
          if (tabUb[idx] != 255 && keyEquals<W>(tabKey.data(), idx, a)) {
            if (ub < tabUb[idx]) tabUb[idx] = static_cast<unsigned char>(ub);
          } else {
            for (int w = 0; w < W; ++w) tabKey[W * idx + w] = a[w];
            tabUb[idx] = static_cast<unsigned char>(ub);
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
  std::vector<unsigned char> tabUb;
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
        searchComponent<1>(k, cells, segCount, segMask, attack, localSeg,
                           path, searchBest, solutions, base, nodes, tabKey,
                           tabUb);
      else if (words == 2)
        searchComponent<2>(k, cells, segCount, segMask, attack, localSeg,
                           path, searchBest, solutions, base, nodes, tabKey,
                           tabUb);
      else
        searchComponent<3>(k, cells, segCount, segMask, attack, localSeg,
                           path, searchBest, solutions, base, nodes, tabKey,
                           tabUb);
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