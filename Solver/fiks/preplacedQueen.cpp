// Pre-placed N-Queens Solver (V8.5 — zero-stack-row emit + iterative peel + unrolled 2-row leaf)
#include <cstdint>
#include <utility>
#include <vector>

#include "nqueens.h"

namespace {

using u32 = uint32_t;
using u64 = uint64_t;
using Sols = std::vector<std::vector<int>>;

#define AI __attribute__((always_inline)) inline
#define NI __attribute__((noinline))

AI int ctz(u32 x) { return __builtin_ctz(x); }
AI int pop(u32 x) { return __builtin_popcount(x); }

AI void emitBoard(Sols& res, int n, u64 board) {
  int* p = res.emplace_back(size_t(n)).data();
  for (int r = 0; r < n; ++r) p[r] = int((board >> (r * 4)) & 15u);
}

struct SearchCtx {
  int n1;
  int count;
  u64 sol_buf[14200];

  void dfs(int rem_cnt, u32 unfixed, u32 free_c, u32 d1, u32 d2, u64 board) {
    while (rem_cnt > 2) {
      int best_r = 0;
      u32 best_av = 0;
      int best_pc = 16;
      u32 col_once = 0;

      for (u32 rem = unfixed; rem;) {
        const u32 rb = rem & -rem;
        rem ^= rb;
        const int r = ctz(rb);
        const u32 av = free_c & ~(d1 >> r) & ~(d2 >> (n1 - r));
        if (!av) return;
        if (!(av & (av - 1u))) {
          best_pc = 1;
          best_r = r;
          best_av = av;
          break;
        }
        col_once |= av;
        const int pc = pop(av);
        if (pc < best_pc) {
          best_pc = pc;
          best_r = r;
          best_av = av;
        }
      }
      if (best_pc == 1) {
        unfixed ^= 1u << best_r;
        free_c ^= best_av;
        d1 |= best_av << best_r;
        d2 |= best_av << (n1 - best_r);
        board |= u64(ctz(best_av)) << (best_r * 4);
        --rem_cnt;
        continue;
      }
      if (col_once != free_c) return;

      const u32 next_unfixed = unfixed ^ (1u << best_r);
      const int sh2 = n1 - best_r;
      const int bsh = best_r * 4;
      while (best_av) {
        const u32 b = best_av & -best_av;
        best_av ^= b;
        dfs(rem_cnt - 1, next_unfixed, free_c ^ b, d1 | (b << best_r), d2 | (b << sh2),
            board | (u64(ctz(b)) << bsh));
      }
      return;
    }

    const int r0 = ctz(unfixed);
    const int r1 = ctz(unfixed ^ (1u << r0));
    const int s0 = n1 - r0;
    const int s1 = n1 - r1;
    u32 av0 = free_c & ~(d1 >> r0) & ~(d2 >> s0);
    while (av0) {
      const u32 b = av0 & -av0;
      av0 ^= b;
      const u32 av1 = (free_c ^ b) & ~((d1 | (b << r0)) >> r1) & ~((d2 | (b << s0)) >> s1);
      if (av1) {
        sol_buf[count++] = board | (u64(ctz(b)) << (r0 * 4)) | (u64(ctz(av1)) << (r1 * 4));
      }
    }
  }

  void dfsNormal(int r, u32 full, u32 cols, u32 ld, u32 rd, u64 board) {
    u32 av = full & ~(cols | ld | rd);
    if (!av) return;
    if (r == n1 - 1) {
      const u32 ld1 = ld << 1, rd1 = rd >> 1;
      do {
        const u32 b = av & -av;
        av ^= b;
        const u32 av1 = full & ~(cols | b | ld1 | (b << 1) | rd1 | (b >> 1));
        if (av1) {
          sol_buf[count++] = board | (u64(ctz(b)) << (r * 4)) | (u64(ctz(av1)) << (n1 * 4));
        }
      } while (av);
      return;
    }
    const int bsh = r * 4;
    do {
      const u32 b = av & -av;
      av ^= b;
      dfsNormal(r + 1, full, cols | b, (ld | b) << 1, (rd | b) >> 1, board | (u64(ctz(b)) << bsh));
    } while (av);
  }
};

NI Sols solveSearch(int n, int m, u32 unfixed, u32 free_c, u32 d1, u32 d2, u64 board) {
  SearchCtx ctx;
  ctx.n1 = n - 1;
  ctx.count = 0;
  ctx.dfs(m, unfixed, free_c, d1, d2, board);
  if (ctx.count == 0) return {};
  Sols res;
  res.reserve(size_t(ctx.count));
  for (int i = 0; i < ctx.count; ++i) emitBoard(res, n, ctx.sol_buf[i]);
  return res;
}

NI Sols solveMirror(int n) {
  SearchCtx ctx;
  ctx.n1 = n - 1;
  ctx.count = 0;
  const u32 full = (1u << n) - 1u;
  const int half = n >> 1;
  for (int c0 = 0; c0 < half; ++c0) {
    const u32 b0 = 1u << c0;
    ctx.dfsNormal(1, full, b0, b0 << 1, b0 >> 1, u64(c0));
  }
  if (n & 1) {
    const u32 b0 = 1u << half;
    u32 av1 = ((1u << half) - 1u) & ~(b0 | (b0 << 1) | (b0 >> 1));
    while (av1) {
      const u32 b1 = av1 & -av1;
      av1 ^= b1;
      ctx.dfsNormal(2, full, b0 | b1, ((b0 << 1) | b1) << 1, ((b0 >> 1) | b1) >> 1,
                    u64(half) | (u64(ctz(b1)) << 4));
    }
  }
  if (ctx.count == 0) return {};
  Sols res;
  res.reserve(size_t(ctx.count * 2));
  for (int i = 0; i < ctx.count; ++i) {
    const u64 b = ctx.sol_buf[i];
    int* p0 = res.emplace_back(size_t(n)).data();
    int* p1 = res.emplace_back(size_t(n)).data();
    for (int r = 0; r < n; ++r) {
      const int c = int((b >> (r * 4)) & 15u);
      p0[r] = c;
      p1[r] = n - 1 - c;
    }
  }
  return res;
}

#undef AI
#undef NI

}  // namespace

std::vector<std::vector<int>> solvePreplaced(int n, const std::vector<std::pair<int, int>>& preplaced) {
  if (n <= 0 || n > 12) return {};
  if (preplaced.empty() && n >= 7) return solveMirror(n);

  const int n1 = n - 1;
  const u32 full = (1u << n) - 1u;
  u32 unfixed = full;
  u32 free_c = full;
  u32 d1 = 0;
  u32 d2 = 0;
  u64 board = 0;

  for (const auto& p : preplaced) {
    const int r = p.first;
    const int c = p.second;
    if (r < 0 || r >= n || c < 0 || c >= n) return {};
    const u32 rb = 1u << r;
    if (!(unfixed & rb)) {
      if (int((board >> (r * 4)) & 15u) == c) continue;
      return {};
    }
    const u32 cb = 1u << c;
    const u32 b1 = cb << r;
    const u32 b2 = cb << (n1 - r);
    if (!(free_c & cb) || (d1 & b1) || (d2 & b2)) return {};
    unfixed ^= rb;
    free_c ^= cb;
    d1 |= b1;
    d2 |= b2;
    board |= u64(c) << (r * 4);
  }

  while (unfixed) {
    bool changed = false;
    u32 col_once = 0;
    u32 col_twice = 0;
    for (u32 rem = unfixed; rem;) {
      const u32 rb = rem & -rem;
      rem ^= rb;
      const int r = ctz(rb);
      const u32 av = free_c & ~(d1 >> r) & ~(d2 >> (n1 - r));
      if (!av) return {};
      if (!(av & (av - 1u))) {
        const int c = ctz(av);
        unfixed ^= rb;
        free_c ^= av;
        d1 |= av << r;
        d2 |= av << (n1 - r);
        board |= u64(c) << (r * 4);
        changed = true;
      } else {
        col_twice |= col_once & av;
        col_once |= av;
      }
    }
    if (changed) continue;
    if (col_once != free_c) return {};
    const u32 hidden = col_once & ~col_twice;
    if (!hidden) break;
    const u32 cb = hidden & -hidden;
    const int c = ctz(cb);
    for (u32 rem = unfixed; rem;) {
      const u32 rb = rem & -rem;
      rem ^= rb;
      const int r = ctz(rb);
      const u32 av = free_c & ~(d1 >> r) & ~(d2 >> (n1 - r));
      if (av & cb) {
        unfixed ^= rb;
        free_c ^= cb;
        d1 |= cb << r;
        d2 |= cb << (n1 - r);
        board |= u64(c) << (r * 4);
        changed = true;
        break;
      }
    }
    if (!changed) break;
  }

  if (!unfixed) {
    Sols res;
    res.reserve(1);
    emitBoard(res, n, board);
    return res;
  }

  const int m = pop(unfixed);
  if (m == 1) {
    const int r0 = ctz(unfixed);
    u32 av = free_c & ~(d1 >> r0) & ~(d2 >> (n1 - r0));
    Sols res;
    res.reserve(size_t(pop(av)));
    while (av) {
      const u32 b = av & -av;
      av ^= b;
      emitBoard(res, n, board | (u64(ctz(b)) << (r0 * 4)));
    }
    return res;
  }
  if (m == 2) {
    const int r0 = ctz(unfixed);
    const int r1 = ctz(unfixed ^ (1u << r0));
    const int s0 = n1 - r0;
    const int s1 = n1 - r1;
    u32 av0 = free_c & ~(d1 >> r0) & ~(d2 >> s0);
    u64 sol0 = 0, sol1 = 0;
    int cnt = 0;
    while (av0) {
      const u32 b = av0 & -av0;
      av0 ^= b;
      const u32 av1 = (free_c ^ b) & ~((d1 | (b << r0)) >> r1) & ~((d2 | (b << s0)) >> s1);
      if (av1) {
        const u64 sol = board | (u64(ctz(b)) << (r0 * 4)) | (u64(ctz(av1)) << (r1 * 4));
        if (cnt == 0) sol0 = sol;
        else sol1 = sol;
        ++cnt;
      }
    }
    if (cnt == 0) return {};
    Sols res;
    res.reserve(size_t(cnt));
    emitBoard(res, n, sol0);
    if (cnt == 2) emitBoard(res, n, sol1);
    return res;
  }

  return solveSearch(n, m, unfixed, free_c, d1, d2, board);
}
