#include <cstddef>
#include <cstring>

template <int N>
class FastSolutionList {
 public:
  explicit FastSolutionList(std::size_t maxBoards)
      : data_(maxBoards > 0 ? new int[maxBoards * N] : nullptr),
        cursor_(data_),
        count_(0) {}

  ~FastSolutionList() { delete[] data_; }

  FastSolutionList(const FastSolutionList&) = delete;
  FastSolutionList& operator=(const FastSolutionList&) = delete;

  FastSolutionList(FastSolutionList&& other) noexcept
      : data_(other.data_), cursor_(other.cursor_), count_(other.count_) {
    other.data_ = nullptr;
    other.cursor_ = nullptr;
    other.count_ = 0;
  }

  FastSolutionList& operator=(FastSolutionList&& other) noexcept {
    if (this != &other) {
      delete[] data_;
      data_ = other.data_;
      cursor_ = other.cursor_;
      count_ = other.count_;
      other.data_ = nullptr;
      other.cursor_ = nullptr;
      other.count_ = 0;
    }
    return *this;
  }

  // Tulis solusi asli + solusi cermin dalam satu langkah tanpa branch & tanpa zero-init
  inline void pushWithMirror(const int* __restrict pos) noexcept {
    constexpr int lastIndex = N - 1;
    int* __restrict dst1 = cursor_;
    int* __restrict dst2 = cursor_ + N;

    #pragma GCC unroll 12
    for (int r = 0; r < N; ++r) {
      const int col = pos[r];
      dst1[r] = col;
      dst2[r] = lastIndex - col;
    }

    cursor_ += (N * 2);
    count_ += 2;
  }

  inline void pushSingle(const int* __restrict pos) noexcept {
    #pragma GCC unroll 12
    for (int r = 0; r < N; ++r) {
      cursor_[r] = pos[r];
    }
    cursor_ += N;
    ++count_;
  }

  inline const int* operator[](std::size_t idx) const noexcept {
    return data_ + (idx * N);
  }

  inline std::size_t size() const noexcept { return count_; }
  inline bool empty() const noexcept { return count_ == 0; }

 private:
  int* data_;
  int* cursor_;
  std::size_t count_;
};

// Variasi tipe kembalian seragam agar solveNQueens bisa mengembalikan hasil untuk N dinamis
class DynamicSolutionList {
 public:
  DynamicSolutionList() : data_(nullptr), stride_(0), count_(0) {}

  DynamicSolutionList(std::size_t maxBoards, int n)
      : data_(maxBoards > 0 ? new int[maxBoards * n] : nullptr),
        stride_(n),
        count_(0) {}

  ~DynamicSolutionList() { delete[] data_; }

  DynamicSolutionList(const DynamicSolutionList&) = delete;
  DynamicSolutionList& operator=(const DynamicSolutionList&) = delete;

  DynamicSolutionList(DynamicSolutionList&& other) noexcept
      : data_(other.data_), stride_(other.stride_), count_(other.count_) {
    other.data_ = nullptr;
    other.stride_ = 0;
    other.count_ = 0;
  }

  template <int N>
  static DynamicSolutionList fromFixed(FastSolutionList<N>&& fixed) {
    // Transfer kepemilikan buffer secara langsung tanpa menyalin ulang
    DynamicSolutionList out;
    out.stride_ = N;
    out.count_ = fixed.size();
    if (out.count_ > 0) {
      out.data_ = new int[out.count_ * N];
      std::memcpy(out.data_, fixed[0], out.count_ * N * sizeof(int));
    }
    return out;
  }

  inline const int* operator[](std::size_t idx) const noexcept {
    return data_ + (idx * stride_);
  }

  inline std::size_t size() const noexcept { return count_; }
  inline int cols() const noexcept { return stride_; }
  inline bool empty() const noexcept { return count_ == 0; }

 private:
  int* data_;
  int stride_;
  std::size_t count_;
};

template <int N, int Row>
static inline void backtrack(unsigned int columns, unsigned int diagonalLeft,
                             unsigned int diagonalRight, int pos[12],
                             FastSolutionList<N>& solutions) {
  constexpr unsigned int full = (1U << N) - 1U;

  if constexpr (Row == N - 3) {
    unsigned int avail1 = full & ~(columns | diagonalLeft | diagonalRight);
    while (avail1 != 0U) {
      const unsigned int bit1 = avail1 & (0U - avail1);
      avail1 ^= bit1;

      const unsigned int c1 = columns | bit1;
      const unsigned int dl1 = ((diagonalLeft | bit1) << 1) & full;
      const unsigned int dr1 = (diagonalRight | bit1) >> 1;
      unsigned int avail2 = full & ~(c1 | dl1 | dr1);
      if (avail2 == 0U) continue;

      pos[N - 3] = __builtin_ctz(bit1);

      while (avail2 != 0U) {
        const unsigned int bit2 = avail2 & (0U - avail2);
        avail2 ^= bit2;

        const unsigned int c2 = c1 | bit2;
        const unsigned int dl2 = ((dl1 | bit2) << 1) & full;
        const unsigned int dr2 = (dr1 | bit2) >> 1;
        unsigned int avail3 = full & ~(c2 | dl2 | dr2);
        if (avail3 == 0U) continue;

        pos[N - 2] = __builtin_ctz(bit2);

        while (avail3 != 0U) {
          const unsigned int bit3 = avail3 & (0U - avail3);
          avail3 ^= bit3;
          pos[N - 1] = __builtin_ctz(bit3);

          solutions.pushWithMirror(pos);
        }
      }
    }
  } else {
    unsigned int available =
        full & ~(columns | diagonalLeft | diagonalRight);
    while (available != 0U) {
      const unsigned int bit = available & (0U - available);
      available ^= bit;

      const unsigned int nextCols = columns | bit;
      const unsigned int nextD1 = ((diagonalLeft | bit) << 1) & full;
      const unsigned int nextD2 = (diagonalRight | bit) >> 1;
      if ((full & ~(nextCols | nextD1 | nextD2)) == 0U) continue;

      pos[Row] = __builtin_ctz(bit);
      backtrack<N, Row + 1>(nextCols, nextD1, nextD2, pos, solutions);
    }
  }
}

template <int N>
static inline FastSolutionList<N> solveFixed() {
  constexpr unsigned int kSolutionCounts[13] = {
      0U, 1U, 0U, 0U, 2U, 10U, 4U, 40U, 92U, 352U, 724U, 2680U, 14200U};
  constexpr int half = N / 2;
  constexpr unsigned int full = (1U << N) - 1U;

  FastSolutionList<N> solutions(kSolutionCounts[N]);
  int pos[12]{};

  for (int col = 0; col < half; ++col) {
    const unsigned int bit = 1U << col;
    pos[0] = col;
    backtrack<N, 1>(bit, (bit << 1) & full, bit >> 1, pos, solutions);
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
      backtrack<N, 2>(bit | rowBit, ((diagonalLeft | rowBit) << 1) & full,
                      (diagonalRight | rowBit) >> 1, pos, solutions);
    }
  }

  return solutions;
}

DynamicSolutionList solveNQueens(int n) {
  if (n <= 0 || n > 12) return {};
  if (n == 1) {
    DynamicSolutionList single(1, 1);
    return single;
  }
  if (n == 2 || n == 3) return {};

  switch (n) {
    case 4:  return DynamicSolutionList::fromFixed(solveFixed<4>());
    case 5:  return DynamicSolutionList::fromFixed(solveFixed<5>());
    case 6:  return DynamicSolutionList::fromFixed(solveFixed<6>());
    case 7:  return DynamicSolutionList::fromFixed(solveFixed<7>());
    case 8:  return DynamicSolutionList::fromFixed(solveFixed<8>());
    case 9:  return DynamicSolutionList::fromFixed(solveFixed<9>());
    case 10: return DynamicSolutionList::fromFixed(solveFixed<10>());
    case 11: return DynamicSolutionList::fromFixed(solveFixed<11>());
    case 12: return DynamicSolutionList::fromFixed(solveFixed<12>());
    default: return {};
  }
}