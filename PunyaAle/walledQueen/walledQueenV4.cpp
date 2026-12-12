#include <algorithm>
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

static void searchComponent(
    int index, int segmentCount, int placed, int wordCount,
    const int order[144], const int horizontalCells[144][144],
    const int horizontalCellCounts[144], const int cellSegments[144][4],
    const unsigned long long remainingMasks[3][145][3],
    const int remainingCounts[3][145], unsigned long long used[3][3],
    int path[144], int& best,
    std::vector<std::vector<int>>& componentBoards) {
  int upperBound = segmentCount - index;
  for (int direction = 0; direction < 3; ++direction) {
    int available = remainingCounts[direction][index];
    for (int word = 0; word < wordCount; ++word) {
      available -= __builtin_popcountll(
          used[direction][word] & remainingMasks[direction][index][word]);
    }
    if (available < upperBound) upperBound = available;
  }
  if (placed + upperBound < best) return;

  if (index == segmentCount) {
    if (placed > best) {
      best = placed;
      componentBoards.clear();
    }
    if (placed == best && placed > 0) {
      componentBoards.emplace_back(path, path + placed);
    }
    return;
  }

  const int horizontalSegment = order[index];
  for (int item = 0; item < horizontalCellCounts[horizontalSegment]; ++item) {
    const int cell = horizontalCells[horizontalSegment][item];
    int words[3];
    unsigned long long bits[3];
    bool canPlace = true;
    for (int direction = 0; direction < 3; ++direction) {
      const int segment = cellSegments[cell][direction + 1];
      words[direction] = segment >> 6;
      bits[direction] = 1ULL << (segment & 63);
      if ((used[direction][words[direction]] & bits[direction]) != 0ULL)
        canPlace = false;
    }

    if (!canPlace) continue;
    for (int direction = 0; direction < 3; ++direction)
      used[direction][words[direction]] |= bits[direction];
    path[placed] = cell;
    searchComponent(index + 1, segmentCount, placed + 1, wordCount, order,
                    horizontalCells, horizontalCellCounts, cellSegments,
                    remainingMasks, remainingCounts, used, path, best,
                    componentBoards);
    for (int direction = 0; direction < 3; ++direction)
      used[direction][words[direction]] ^= bits[direction];
  }

  if (placed + segmentCount - index - 1 >= best) {
    searchComponent(index + 1, segmentCount, placed, wordCount, order,
                    horizontalCells, horizontalCellCounts, cellSegments,
                    remainingMasks, remainingCounts, used, path, best,
                    componentBoards);
  }
}

static std::vector<std::vector<std::pair<int, int>>> solveWithWalls(
    const int cellRows[144], const int cellCols[144],
    const int cellSegments[144][4], const int horizontalCells[144][144],
    const int horizontalCellCounts[144], int componentCount,
    const int componentCells[144][144], const int componentCellCounts[144]) {
  std::vector<std::vector<std::pair<int, int>>> boards(1);
  int path[144];

  for (int component = 0; component < componentCount; ++component) {
    int order[144];
    int segmentCount = 0;
    bool seenHorizontal[144]{};
    int maxSegmentId = 0;
    for (int item = 0; item < componentCellCounts[component]; ++item) {
      const int cell = componentCells[component][item];
      const int horizontal = cellSegments[cell][0];
      if (!seenHorizontal[horizontal]) {
        seenHorizontal[horizontal] = true;
        order[segmentCount++] = horizontal;
      }
      for (int direction = 1; direction < 4; ++direction)
        if (cellSegments[cell][direction] > maxSegmentId)
          maxSegmentId = cellSegments[cell][direction];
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

    const int wordCount = (maxSegmentId >> 6) + 1;
    unsigned long long remainingMasks[3][145][3]{};
    int remainingCounts[3][145]{};
    for (int index = segmentCount - 1; index >= 0; --index) {
      for (int direction = 0; direction < 3; ++direction) {
        remainingCounts[direction][index] =
            remainingCounts[direction][index + 1];
        for (int word = 0; word < wordCount; ++word) {
          remainingMasks[direction][index][word] =
              remainingMasks[direction][index + 1][word];
        }
      }
      const int horizontal = order[index];
      for (int item = 0; item < horizontalCellCounts[horizontal]; ++item) {
        const int cell = horizontalCells[horizontal][item];
        for (int direction = 0; direction < 3; ++direction) {
          const int segment = cellSegments[cell][direction + 1];
          const int word = segment >> 6;
          const unsigned long long bit = 1ULL << (segment & 63);
          if ((remainingMasks[direction][index][word] & bit) == 0ULL) {
            remainingMasks[direction][index][word] |= bit;
            ++remainingCounts[direction][index];
          }
        }
      }
    }

    unsigned long long used[3][3]{};
    int best = 0;
    std::vector<std::vector<int>> componentBoards;
    searchComponent(0, segmentCount, 0, wordCount, order, horizontalCells,
                    horizontalCellCounts, cellSegments,
                    remainingMasks, remainingCounts, used, path, best,
                    componentBoards);

    const size_t previousBoardCount = boards.size();
    boards.reserve(previousBoardCount * componentBoards.size());
    if (componentBoards.size() == 1) {
      for (auto& board : boards) {
        for (int cell : componentBoards[0])
          board.emplace_back(cellRows[cell], cellCols[cell]);
      }
      continue;
    }

    for (size_t boardIndex = 0; boardIndex < previousBoardCount;
         ++boardIndex) {
      const std::vector<std::pair<int, int>> previous = boards[boardIndex];
      for (int cell : componentBoards[0])
        boards[boardIndex].emplace_back(cellRows[cell], cellCols[cell]);

      for (size_t localIndex = 1; localIndex < componentBoards.size();
           ++localIndex) {
        std::vector<std::pair<int, int>> board = previous;
        board.reserve(previous.size() + componentBoards[localIndex].size());
        for (int cell : componentBoards[localIndex])
          board.emplace_back(cellRows[cell], cellCols[cell]);
        boards.push_back(std::move(board));
      }
    }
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
