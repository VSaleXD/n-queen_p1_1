#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace {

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

static void backtrackOpen(
    int n, int row, unsigned int full, unsigned int columns,
    unsigned int diagonalLeft, unsigned int diagonalRight, int pos[12],
    std::vector<std::vector<std::pair<int, int>>>& boards) {
  if (row == n) {
    std::vector<std::pair<int, int>> board;
    board.reserve(n);
    for (int r = 0; r < n; ++r) board.emplace_back(r, pos[r]);
    boards.push_back(std::move(board));

    std::vector<std::pair<int, int>> reflected;
    reflected.reserve(n);
    for (int r = 0; r < n; ++r)
      reflected.emplace_back(r, n - 1 - pos[r]);
    boards.push_back(std::move(reflected));
    return;
  }

  unsigned int available =
      full & ~(columns | diagonalLeft | diagonalRight);
  while (available != 0U) {
    const unsigned int bit = available & (0U - available);
    available ^= bit;
    pos[row] = __builtin_ctz(bit);
    backtrackOpen(n, row + 1, full, columns | bit,
                  ((diagonalLeft | bit) << 1) & full,
                  (diagonalRight | bit) >> 1, pos, boards);
  }
}

static std::vector<std::vector<std::pair<int, int>>> solveOpen(int n) {
  constexpr int solutionCounts[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
  const unsigned int full = (1U << n) - 1U;
  const int half = n / 2;
  std::vector<std::vector<std::pair<int, int>>> boards;
  boards.reserve(solutionCounts[n]);
  int pos[12]{};

  for (int col = 0; col < half; ++col) {
    const unsigned int bit = 1U << col;
    pos[0] = col;
    backtrackOpen(n, 1, full, bit, (bit << 1) & full, bit >> 1, pos,
                  boards);
  }

  if (n % 2 != 0) {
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
      backtrackOpen(n, 2, full, bit | rowBit,
                    ((diagonalLeft | rowBit) << 1) & full,
                    (diagonalRight | rowBit) >> 1, pos, boards);
    }
  }

  return boards;
}

template <int W>
static void searchComponent(
    int segmentCount, const int candStart[145], const int candCell[144],
    const unsigned long long candMask[144][7],
    const unsigned long long suffixMask[145][3][7],
    const int suffixCount[145][3], int path[144], int& best,
    std::vector<int>& solutions, size_t base) {
  unsigned long long used[145][7];
  int nextCandidate[145];
  bool took[145];
  for (int word = 0; word < W; ++word) used[0][word] = 0ULL;

  int level = 0;
  int placed = 0;
  bool descend = true;

  for (;;) {
    if (descend) {
      int upperBound = segmentCount - level;
      for (int d = 0; d < 3; ++d) {
        int available = suffixCount[level][d];
        for (int w = 0; w < W; ++w)
          available -= __builtin_popcountll(used[level][w] &
                                            suffixMask[level][d][w]);
        if (available < upperBound) upperBound = available;
      }
      bool alive = placed + upperBound >= best;
      if (alive && level == segmentCount) {
        if (placed > best) {
          best = placed;
          solutions.resize(base);
        }
        if (placed == best && placed > 0)
          solutions.insert(solutions.end(), path, path + placed);
        alive = false;
      }
      if (alive) {
        nextCandidate[level] = candStart[level];
      } else {
        descend = false;
      }
    }

    if (!descend) {
      if (level == 0) break;
      --level;
      if (took[level]) --placed;
    }

    int p = nextCandidate[level];
    const int end = candStart[level + 1];
    while (p < end) {
      unsigned long long clash = 0ULL;
      for (int w = 0; w < W; ++w)
        clash |= used[level][w] & candMask[p][w];
      if (clash == 0ULL) break;
      ++p;
    }

    if (p < end) {
      nextCandidate[level] = p + 1;
      for (int w = 0; w < W; ++w)
        used[level + 1][w] = used[level][w] | candMask[p][w];
      path[placed++] = candCell[p];
      took[level] = true;
      ++level;
      descend = true;
      continue;
    }

    if (p == end) {
      nextCandidate[level] = end + 1;
      if (placed + segmentCount - level - 1 >= best) {
        for (int w = 0; w < W; ++w)
          used[level + 1][w] = used[level][w];
        took[level] = false;
        ++level;
        descend = true;
        continue;
      }
    }
    descend = false;
  }
}

static std::vector<std::vector<std::pair<int, int>>> solveWithWalls(
    const int cellRows[144], const int cellCols[144],
    const int cellSegments[144][4], const int horizontalCells[144][144],
    const int horizontalCellCounts[144], int componentCount,
    const int componentCells[144][144], const int componentCellCounts[144]) {
  // Each attack direction gets disjoint IDs in a component.
  int idOf[3][144];
  for (int d = 0; d < 3; ++d)
    for (int i = 0; i < 144; ++i) idOf[d][i] = -1;
  bool seenHorizontal[144]{};

  std::vector<int> solutions;
  size_t componentOffset[144];
  size_t componentSolutionCount[144];
  int componentBest[144];
  int path[144];

  for (int component = 0; component < componentCount; ++component) {
    int order[144];
    int segmentCount = 0;
    for (int item = 0; item < componentCellCounts[component]; ++item) {
      const int horizontal = cellSegments[componentCells[component][item]][0];
      if (!seenHorizontal[horizontal]) {
        seenHorizontal[horizontal] = true;
        order[segmentCount++] = horizontal;
      }
    }
    for (int i = 1; i < segmentCount; ++i) {
      const int current = order[i];
      int j = i;
      while (j > 0 &&
             horizontalCellCounts[order[j - 1]] >
                 horizontalCellCounts[current]) {
        order[j] = order[j - 1];
        --j;
      }
      order[j] = current;
    }

    // Kandidat diratakan menurut urutan segmen horizontal.
    int candStart[145];
    int candCell[144];
    int candId[144][3];
    unsigned long long candMask[144][7];
    int idCount = 0;
    int candCount = 0;
    for (int d = 0; d < 3; ++d)
      for (int i = 0; i < 144; ++i) idOf[d][i] = -1;
    for (int i = 0; i < segmentCount; ++i) {
      candStart[i] = candCount;
      const int horizontal = order[i];
      for (int item = 0; item < horizontalCellCounts[horizontal]; ++item) {
        const int cell = horizontalCells[horizontal][item];
        candCell[candCount] = cell;
        for (int d = 0; d < 3; ++d) {
          const int segment = cellSegments[cell][d + 1];
          if (idOf[d][segment] < 0) idOf[d][segment] = idCount++;
          candId[candCount][d] = idOf[d][segment];
        }
        ++candCount;
      }
    }
    candStart[segmentCount] = candCount;

    const int wordCount = (idCount + 63) / 64;
    for (int c = 0; c < candCount; ++c) {
      for (int w = 0; w < 7; ++w) candMask[c][w] = 0ULL;
      for (int d = 0; d < 3; ++d) {
        const int id = candId[c][d];
        candMask[c][id >> 6] |= 1ULL << (id & 63);
      }
    }

    // Segmen yang masih terjangkau oleh sufiks (per arah) untuk upper bound.
    unsigned long long suffixMask[145][3][7];
    int suffixCount[145][3];
    for (int d = 0; d < 3; ++d) {
      suffixCount[segmentCount][d] = 0;
      for (int w = 0; w < 7; ++w)
        suffixMask[segmentCount][d][w] = 0ULL;
    }
    for (int i = segmentCount - 1; i >= 0; --i) {
      for (int d = 0; d < 3; ++d) {
        suffixCount[i][d] = suffixCount[i + 1][d];
        for (int w = 0; w < 7; ++w)
          suffixMask[i][d][w] = suffixMask[i + 1][d][w];
      }
      for (int c = candStart[i]; c < candStart[i + 1]; ++c) {
        for (int d = 0; d < 3; ++d) {
          const int id = candId[c][d];
          const unsigned long long bit = 1ULL << (id & 63);
          if ((suffixMask[i][d][id >> 6] & bit) == 0ULL) {
            suffixMask[i][d][id >> 6] |= bit;
            ++suffixCount[i][d];
          }
        }
      }
    }

    int best = 0;
    const size_t base = solutions.size();
    if (wordCount == 1)
      searchComponent<1>(segmentCount, candStart, candCell, candMask,
                         suffixMask, suffixCount, path, best, solutions,
                         base);
    else if (wordCount == 2)
      searchComponent<2>(segmentCount, candStart, candCell, candMask,
                         suffixMask, suffixCount, path, best, solutions,
                         base);
    else if (wordCount == 3)
      searchComponent<3>(segmentCount, candStart, candCell, candMask,
                         suffixMask, suffixCount, path, best, solutions,
                         base);
    else if (wordCount == 4)
      searchComponent<4>(segmentCount, candStart, candCell, candMask,
                         suffixMask, suffixCount, path, best, solutions,
                         base);
    else if (wordCount == 5)
      searchComponent<5>(segmentCount, candStart, candCell, candMask,
                         suffixMask, suffixCount, path, best, solutions,
                         base);
    else if (wordCount == 6)
      searchComponent<6>(segmentCount, candStart, candCell, candMask,
                         suffixMask, suffixCount, path, best, solutions,
                         base);
    else
      searchComponent<7>(segmentCount, candStart, candCell, candMask,
                         suffixMask, suffixCount, path, best, solutions,
                         base);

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

  std::vector<std::vector<std::pair<int, int>>> boards;
  boards.reserve(total);
  int selected[144];
  for (size_t index = 0; index < total; ++index) {
    size_t g = index;
    for (int k = componentCount - 1; k >= 0; --k) {
      const size_t count = componentSolutionCount[k];
      if (count == 1) {
        selected[k] = 0;
      } else if (g < prefix[k]) {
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
      for (int q = 0; q < componentBest[k]; ++q) {
        board.emplace_back(cellRows[solution[q]], cellCols[solution[q]]);
      }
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
  int horizontalCells[144][144]{};
  int horizontalCellCounts[144]{};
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
          if (direction == 0)
            horizontalCells[segment][horizontalCellCounts[segment]++] = cell;
          if (previousCell >= 0) unite(parent, previousCell, cell);
          previousCell = cell;
          currentRow += rowStep[direction];
          currentCol += colStep[direction];
        }
      }
    }
  }

  int rootToComponent[144];
  int componentCells[144][144];
  int componentCellCounts[144]{};
  for (int i = 0; i < 144; ++i) rootToComponent[i] = -1;
  int componentCount = 0;
  for (int cell = 0; cell < cellCount; ++cell) {
    const int root = findRoot(parent, cell);
    if (rootToComponent[root] == -1)
      rootToComponent[root] = componentCount++;
    const int component = rootToComponent[root];
    componentCells[component][componentCellCounts[component]++] = cell;
  }

  return solveWithWalls(cellRows, cellCols, cellSegments, horizontalCells,
                        horizontalCellCounts, componentCount, componentCells,
                        componentCellCounts);
}