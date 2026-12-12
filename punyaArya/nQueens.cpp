// Normal N-Queens Solver (V4.4 — A/B 2b+3: Atk2 split + direct emit + rem_cnt<=3 + N=9 dfs2)
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

#include "nqueens.h"

namespace {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using Sols = std::vector<std::vector<int>>;

constexpr u64 kO = 0x0001000100010001ULL;
constexpr u64 kH = 0x8000800080008000ULL;
constexpr u64 kS16 = 0x7000ULL;
constexpr u64 kAS = 0x7000700070007000ULL;

#define AI __attribute__((always_inline)) inline
#define NI __attribute__((noinline))

AI int ctz(u32 x) { return __builtin_ctz(x); }
AI int clz(u32 x) { return __builtin_clz(x); }
AI int ctz64(u64 x) { return __builtin_ctzll(x); }
AI int clz64(u64 x) { return __builtin_clzll(x); }
AI int pop(u32 x) { return __builtin_popcount(x); }
AI u32 absd(int a, int b) { return u32(a > b ? a - b : b - a); }
AI int dctr(int n, int x) { const int d = 2 * x - (n - 1); return d >= 0 ? d : -d; }
AI bool dead2(u64 a, u64 b) { return (((a - kO) | (b - kO)) & kH) != 0; }
AI bool dead3(u64 a, u64 b, u64 c) { return (((a - kO) | (b - kO) | (c - kO)) & kH) != 0; }

// Scalar ternary capacities prevent Clang from emitting a .rodata lookup table.

AI void setLane(u64& m0, u64& m1, u64& m2, int l, u64 v) {
  if (l < 4) m0 = (m0 & ~(0xFFFFULL << (l * 16))) | (v << (l * 16));
  else if (l < 8) m1 = (m1 & ~(0xFFFFULL << ((l - 4) * 16))) | (v << ((l - 4) * 16));
  else m2 = (m2 & ~(0xFFFFULL << ((l - 8) * 16))) | (v << ((l - 8) * 16));
}

AI u64 atk4(const u8* d, u32 b) {
  const u32 a0 = (b | (b << d[0]) | (b >> d[0])) & 0x0FFFu;
  const u32 a1 = (b | (b << d[1]) | (b >> d[1])) & 0x0FFFu;
  const u32 a2 = (b | (b << d[2]) | (b >> d[2])) & 0x0FFFu;
  const u32 a3 = (b | (b << d[3]) | (b >> d[3])) & 0x0FFFu;
  return u64(a0) | (u64(a1) << 16) | (u64(a2) << 32) | (u64(a3) << 48);
}

// Only called when cur[n1] == nc0 || cur[nc0] == 0 || cur[c0] == n1.
// (cur[c0] == 0 and cur[nc0] == n1 are impossible due to diagonal attack from (0, c0).)
NI int checkCanonSlow(const u8* cur, int n, int n1) {
  const u8 c0 = cur[0];
  const u8 nc0 = u8(n1 - c0);
  bool sym180 = false;
  bool sym90 = false;

  if (cur[n1] == nc0) {
    int i = 1;
    for (; i < n; ++i) {
      const u8 v = u8(n1 - cur[n1 - i]);
      if (v != cur[i]) {
        if (v < cur[i]) return 0;
        break;
      }
    }
    if (i == n) sym180 = true;
  }

  const bool t5 = (cur[nc0] == 0);
  const bool t6 = (cur[c0] == u8(n1));
  if (t5 | t6) {
    u8 inv[12];
    for (int r = 0; r < n; ++r) inv[cur[r]] = u8(r);
    if (t5) {
      int i = 1;
      for (; i < n; ++i) {
        const u8 v = u8(n1 - inv[i]);
        if (v != cur[i]) {
          if (v < cur[i]) return 0;
          break;
        }
      }
      if (i == n) sym90 = true;
    }
    if (t6) {
      int i = 1;
      for (; i < n; ++i) {
        const u8 v = inv[n1 - i];
        if (v != cur[i]) {
          if (v < cur[i]) return 0;
          break;
        }
      }
      if (i == n) sym90 = true;
    }
  }

  return sym90 ? 2 : (sym180 ? 4 : 8);
}

NI void emitDirectDyn(Sols& res, const u8* cur, int n, int orb) {
  const int n1 = n - 1;
  int b[8][12];
  if (orb == 8) {
    for (int r = 0; r < n; ++r) {
      const int c = cur[r];
      const int mr = n1 - r;
      const int mc = n1 - c;
      b[0][r] = c;
      b[1][r] = mc;
      b[2][mr] = c;
      b[3][mr] = mc;
      b[4][c] = r;
      b[5][c] = mr;
      b[6][mc] = r;
      b[7][mc] = mr;
    }
    res.emplace_back(b[0], b[0] + n);
    res.emplace_back(b[1], b[1] + n);
    res.emplace_back(b[2], b[2] + n);
    res.emplace_back(b[3], b[3] + n);
    res.emplace_back(b[4], b[4] + n);
    res.emplace_back(b[5], b[5] + n);
    res.emplace_back(b[6], b[6] + n);
    res.emplace_back(b[7], b[7] + n);
  } else if (orb == 4) {
    for (int r = 0; r < n; ++r) {
      const int c = cur[r];
      const int mc = n1 - c;
      b[0][r] = c;
      b[1][r] = mc;
      b[2][c] = r;
      b[3][mc] = r;
    }
    res.emplace_back(b[0], b[0] + n);
    res.emplace_back(b[1], b[1] + n);
    res.emplace_back(b[2], b[2] + n);
    res.emplace_back(b[3], b[3] + n);
  } else {
    for (int r = 0; r < n; ++r) {
      const int c = cur[r];
      b[0][r] = c;
      b[1][r] = n1 - c;
    }
    res.emplace_back(b[0], b[0] + n);
    res.emplace_back(b[1], b[1] + n);
  }
}

// Direct bitmask solver for tiny N = 1..6 (zero precomputed placements, zero .rodata)
struct SmallCtx {
  int n, n1, count;
  u32 full;
  u8 cur[6];
  u8 sol_buf[12 * 6];

  void dfs(int r, u32 cols, u32 ld, u32 rd) {
    u32 av = full & ~(cols | ld | rd);
    if (!av) return;
    if (r == n1) {
      cur[r] = u8(ctz(av));
      std::memcpy(sol_buf + count * n, cur, size_t(n));
      ++count;
      return;
    }
    do {
      const u32 b = av & -av;
      av ^= b;
      cur[r] = u8(ctz(b));
      dfs(r + 1, cols | b, (ld | b) << 1, (rd | b) >> 1);
    } while (av);
  }
};

NI Sols solveSmall(int n) {
  SmallCtx s;
  s.n = n;
  s.n1 = n - 1;
  s.count = 0;
  s.full = (1u << n) - 1u;
  s.dfs(0, 0, 0, 0);
  if (s.count == 0) return {};
  Sols res;
  res.reserve(size_t(s.count));
  int row[6];
  for (int i = 0; i < s.count; ++i) {
    const u8* p = s.sol_buf + i * n;
    for (int r = 0; r < n; ++r) row[r] = p[r];
    res.emplace_back(row, row + n);
  }
  return res;
}

// Lean table-free iterative D4 bitmask solver for N = 7, 8, 9 (direct emit, zero sol_buf)
NI Sols solveD4Small(int n) {
  const int n1 = n - 1;
  const int n_m2 = n - 2;
  const int n_m3 = n - 3;
  const int half = n >> 1;
  const u32 full = (1u << n) - 1u;
  const u32 full_no1 = full & ~2u;
  const u32 right_bit = 1u << n1;
  const u32 border = 1u | right_bit;
  const u32 no_border = full & ~border;

  Sols res;
  res.reserve(n == 9 ? 352u : (n == 8 ? 92u : 40u));
  u16 s_av0[8], s_av1[8], s_b2[8], s_cols[8], s_ld[8], s_rd[8];
  u8 cur[10];

  // Branch 1: corner queen at (0, 0)
  cur[0] = 0;
  for (int c1 = 2; c1 < n1; ++c1) {
    cur[1] = u8(c1);
    const u32 b0 = 1u;
    const u32 b1 = 1u << c1;
    u32 cols = b0 | b1;
    u32 ld = ((b0 << 1) | b1) << 1;
    u32 rd = ((b0 >> 1) | b1) >> 1;
    u32 av0 = ((2 <= c1) ? full_no1 : full) & ~(cols | ld | rd);
    u32 av1 = ((3 <= c1) ? full_no1 : full) & ~(cols | (ld << 1) | (rd >> 1));
    if (!av0 || !av1) continue;
    u32 b2 = ((4 <= c1) ? full_no1 : full) & ~(cols | (ld << 2) | (rd >> 2));
    if (!b2) continue;

    int r = 2;
    for (;;) {
      if (!av0) {
        if (r == 2) break;
        --r;
        av0 = s_av0[r]; av1 = s_av1[r]; b2 = s_b2[r];
        cols = s_cols[r]; ld = s_ld[r]; rd = s_rd[r];
        continue;
      }
      const u32 qb = av0 & -av0;
      av0 ^= qb;
      const u32 na1 = av1 & ~(qb | (qb << 1) | (qb >> 1));
      if (!na1) continue;
      const u32 na2 = b2 & ~(qb | (qb << 2) | (qb >> 2));
      if (!na2) continue;
      cur[r] = u8(ctz(qb));
      const u32 nc = cols | qb;
      const u32 nld = (ld | qb) << 1;
      const u32 nrd = (rd | qb) >> 1;
      const int nr = r + 1;
      if (nr == n_m3) {
        const u32 base2 = full & ~(nc | (nld << 2) | (nrd >> 2));
        if (base2) {
          u32 a0 = na1;
          do {
            const u32 qb0 = a0 & -a0; a0 ^= qb0;
            u32 qa1 = na2 & ~(qb0 | (qb0 << 1) | (qb0 >> 1));
            if (qa1) {
              const u32 qa2_0 = base2 & ~(qb0 | (qb0 << 2) | (qb0 >> 2));
              if (qa2_0) {
                cur[n_m3] = u8(ctz(qb0));
                do {
                  const u32 qb1 = qa1 & -qa1; qa1 ^= qb1;
                  const u32 qa2 = qa2_0 & ~(qb1 | (qb1 << 1) | (qb1 >> 1));
                  if (qa2) {
                    cur[n_m2] = u8(ctz(qb1));
                    cur[n1] = u8(ctz(qa2));
                    emitDirectDyn(res, cur, n, 8);
                  }
                } while (qa1);
              }
            }
          } while (a0);
        }
      } else {
        const u32 nb2 = ((nr + 2 <= c1) ? full_no1 : full) & ~(nc | (nld << 2) | (nrd >> 2));
        if (nb2) {
          s_av0[r] = u16(av0); s_av1[r] = u16(av1); s_b2[r] = u16(b2);
          s_cols[r] = u16(cols); s_ld[r] = u16(ld); s_rd[r] = u16(rd);
          r = nr; av0 = na1; av1 = na2; b2 = nb2; cols = nc; ld = nld; rd = nrd;
        }
      }
    }
  }

  // Branch 2: no corner queen
  for (int c0 = 1; c0 < half; ++c0) {
    cur[0] = u8(c0);
    const int r_last = n1 - c0;
    const int r_penult = r_last - 1;
    const bool check_last_m2 = (r_last == n_m2);
    const u32 bot_forbid = ((1u << c0) - 1u) | (full ^ ((1u << (n - c0)) - 1u));
    const u32 bot_mask = full & ~bot_forbid;
    const u8 nc0 = u8(n1 - c0);

    const u32 b0 = 1u << c0;
    u32 cols = b0;
    u32 ld = b0 << 1;
    u32 rd = b0 >> 1;
    u32 av0 = ((1 < c0) ? no_border : full) & ~(cols | ld | rd);
    u32 av1 = ((2 < c0) ? no_border : full) & ~(cols | (ld << 1) | (rd >> 1));
    if (!av0 || !av1) continue;
    u32 b2 = ((3 < c0 || 3 > r_last) ? no_border : full) & ~(cols | (ld << 2) | (rd >> 2));
    if (!b2) continue;

    int r = 1;
    for (;;) {
      if (!av0) {
        if (r == 1) break;
        --r;
        av0 = s_av0[r]; av1 = s_av1[r]; b2 = s_b2[r];
        cols = s_cols[r]; ld = s_ld[r]; rd = s_rd[r];
        continue;
      }
      const u32 qb = av0 & -av0;
      av0 ^= qb;
      u32 na1 = av1 & ~(qb | (qb << 1) | (qb >> 1));
      if (!na1) continue;
      const u32 na2 = b2 & ~(qb | (qb << 2) | (qb >> 2));
      if (!na2) continue;
      cur[r] = u8(ctz(qb));
      const u32 nc = cols | qb;
      const u32 nld = (ld | qb) << 1;
      const u32 nrd = (rd | qb) >> 1;
      const int nr = r + 1;

      if (nr == r_penult) {
        if (!(nc & border)) { na1 &= border; if (!na1) continue; }
      } else if (nr == r_last) {
        if (!(nc & 1u)) na1 &= 1u;
        if (!(nc & right_bit)) na1 &= right_bit;
        if (!na1) continue;
      }

      if (nr == n_m3) {
        const u32 base2 = bot_mask & ~(nc | (nld << 2) | (nrd >> 2));
        if (base2) {
          u32 a0 = na1;
          do {
            const u32 qb0 = a0 & -a0; a0 ^= qb0;
            u32 qa1 = na2 & ~(qb0 | (qb0 << 1) | (qb0 >> 1));
            if (check_last_m2) {
              const u32 nc2 = nc | qb0;
              if (!(nc2 & 1u)) qa1 &= 1u;
              if (!(nc2 & right_bit)) qa1 &= right_bit;
            }
            if (qa1) {
              const u32 qa2_0 = base2 & ~(qb0 | (qb0 << 2) | (qb0 >> 2));
              if (qa2_0) {
                cur[n_m3] = u8(ctz(qb0));
                do {
                  const u32 qb1 = qa1 & -qa1; qa1 ^= qb1;
                  const u32 qa2 = qa2_0 & ~(qb1 | (qb1 << 1) | (qb1 >> 1));
                  if (qa2) {
                    cur[n_m2] = u8(ctz(qb1));
                    cur[n1] = u8(ctz(qa2));
                    int orb = 8;
                    if (cur[n1] == nc0 || cur[nc0] == 0 || cur[c0] == u8(n1)) {
                      orb = checkCanonSlow(cur, n, n1);
                      if (!orb) continue;
                    }
                    emitDirectDyn(res, cur, n, orb);
                  }
                } while (qa1);
              }
            }
          } while (a0);
        }
      } else {
        const int r2 = nr + 2;
        const u32 nb2 = ((r2 < c0 || r2 > r_last) ? no_border : full) & ~(nc | (nld << 2) | (nrd >> 2));
        if (nb2) {
          s_av0[r] = u16(av0); s_av1[r] = u16(av1); s_b2[r] = u16(b2);
          s_cols[r] = u16(cols); s_ld[r] = u16(ld); s_rd[r] = u16(rd);
          r = nr; av0 = na1; av1 = na2; b2 = nb2; cols = nc; ld = nld; rd = nrd;
        }
      }
    }
  }

  return res;
}

// Upgraded SWAR + D4 Engine (for N = 10, 11, 12 — split Atk2/t2, solveLeaf4, direct emit)
struct Atk2 { u64 a0, a1; };

struct SwarTbl {
  u8 lane_to_row[12], row_to_lane[12], lane_dctr[12];
  u8 dist[12][12];
  u64 set0[12], set1[12], set2[12];
  Atk2 t01[11][12];
  u64 t2[11][12];
  u32 center_col_mask, mid_col_mask;
};

struct SwarCtx {
  const SwarTbl* tbl;
  Sols* res;
  int n, n1;
  bool check_canon;
  u8 cur[12];

  NI void record() {
    int orb = 8;
    if (check_canon) {
      const u8 c0 = cur[0];
      const u8 nc0 = u8(n1 - c0);
      if (cur[n1] == nc0 || cur[nc0] == 0 || cur[c0] == u8(n1)) {
        orb = checkCanonSlow(cur, n, n1);
        if (!orb) return;
      }
    }
    emitDirectDyn(*res, cur, n, orb);
  }

  static AI u32 lane2(int k, u64 m0, u64 m1) {
    return (k < 4) ? (u32(m0 >> (k * 16)) & 0x0FFFu) : (u32(m1 >> ((k - 4) * 16)) & 0x0FFFu);
  }
  static AI u32 lane3(int k, u64 m0, u64 m1, u64 m2) {
    if (k < 4) return u32(m0 >> (k * 16)) & 0x0FFFu;
    if (k < 8) return u32(m1 >> ((k - 4) * 16)) & 0x0FFFu;
    return u32(m2 >> ((k - 8) * 16)) & 0x0FFFu;
  }

  AI void solveLeaf2(int k0, int k1, u32 a0, u32 a1, u32 rem_cols) {
    if ((a0 | a1) != rem_cols) return;
    const u32 b0 = rem_cols & -rem_cols, b1 = rem_cols ^ b0;
    const int c0 = ctz(b0), c1 = ctz(b1);
    if (u32(c1 - c0) == tbl->dist[k0][k1]) return;
    const int r0 = tbl->lane_to_row[k0], r1 = tbl->lane_to_row[k1];
    if ((a0 & b0) && (a1 & b1)) { cur[r0] = u8(c0); cur[r1] = u8(c1); record(); }
    if ((a0 & b1) && (a1 & b0)) { cur[r0] = u8(c1); cur[r1] = u8(c0); record(); }
  }

  AI void solveLeaf3(int k0, int k1, int k2, u32 a0, u32 a1, u32 a2, u32 rem_cols) {
    if ((a0 | a1 | a2) != rem_cols) return;
    int p0 = pop(a0), p1 = pop(a1), p2 = pop(a2);
    if (p1 < p0) { std::swap(k0, k1); std::swap(a0, a1); std::swap(p0, p1); }
    if (p2 < p0) { std::swap(k0, k2); std::swap(a0, a2); std::swap(p0, p2); }
    if (p2 < p1) { std::swap(k1, k2); std::swap(a1, a2); }
    const int r0 = tbl->lane_to_row[k0], r1 = tbl->lane_to_row[k1], r2 = tbl->lane_to_row[k2];
    const u32 d01 = tbl->dist[k0][k1], d02 = tbl->dist[k0][k2], d12 = tbl->dist[k1][k2];
    do {
      const u32 b0 = a0 & -a0; a0 ^= b0;
      const u32 na1 = a1 & ~(b0 | (b0 << d01) | (b0 >> d01)); if (!na1) continue;
      const u32 na2 = a2 & ~(b0 | (b0 << d02) | (b0 >> d02)); if (!na2) continue;
      const u32 rem2 = rem_cols ^ b0;
      if ((na1 | na2) != rem2) continue;
      const u32 u0 = rem2 & -rem2, u1 = rem2 ^ u0;
      const int c1 = ctz(u0), c2 = ctz(u1);
      if (u32(c2 - c1) == d12) continue;
      cur[r0] = u8(ctz(b0));
      if ((na1 & u0) && (na2 & u1)) { cur[r1] = u8(c1); cur[r2] = u8(c2); record(); }
      if ((na1 & u1) && (na2 & u0)) { cur[r1] = u8(c2); cur[r2] = u8(c1); record(); }
    } while (a0);
  }

  NI void branchHigh2(u64 m0, u64 m1, u32 meta) {
    const SwarTbl* __restrict T = tbl;
    int best_sc = 100000, best_k = -1; u32 best_av = 0;
    for (u32 ar = (meta >> 12) & 0x0FFFu; ar; ) {
      const int k = 31 - clz(ar); ar ^= 1u << k;
      const u32 v = lane2(k, m0, m1);
      const int sc = pop(v) * 2 + T->lane_dctr[k];
      if (sc < best_sc) { best_sc = sc; best_k = k; best_av = v; }
    }
    const int rk = T->lane_to_row[best_k];
    const u32 bmeta = (meta ^ (1u << (12 + best_k))) - (1u << 24);
    const u64 s0k = T->set0[best_k], s1k = T->set1[best_k];
    const Atk2* ratk = T->t01[best_k];
    while (best_av) {
      const u32 bit = best_av & -best_av; best_av ^= bit;
      const int c = ctz(bit); const auto& ak = ratk[c];
      const u64 nm0 = (m0 & ak.a0) | s0k, nm1 = (m1 & ak.a1) | s1k;
      if (!dead2(nm0, nm1)) { cur[rk] = u8(c); dfs2(nm0, nm1, bmeta ^ bit); }
    }
  }

  NI void branchHigh3(u64 m0, u64 m1, u64 m2, u32 meta) {
    const SwarTbl* __restrict T = tbl;
    int best_sc = 100000, best_k = -1; u32 best_av = 0;
    for (u32 ar = (meta >> 12) & 0x0FFFu; ar; ) {
      const int k = 31 - clz(ar); ar ^= 1u << k;
      const u32 v = lane3(k, m0, m1, m2);
      const int sc = pop(v) * 2 + T->lane_dctr[k];
      if (sc < best_sc) { best_sc = sc; best_k = k; best_av = v; }
    }
    const int rk = T->lane_to_row[best_k];
    const u32 bmeta = (meta ^ (1u << (12 + best_k))) - (1u << 24);
    const u64 s0k = T->set0[best_k], s1k = T->set1[best_k], s2k = T->set2[best_k];
    const Atk2* ratk = T->t01[best_k];
    const u64* ratk2 = T->t2[best_k];
    if ((bmeta & 0x00F00000u) == 0) {
      while (best_av) {
        const u32 bit = best_av & -best_av; best_av ^= bit;
        const int c = ctz(bit); const auto& ak = ratk[c];
        const u64 nm0 = (m0 & ak.a0) | s0k, nm1 = (m1 & ak.a1) | s1k;
        if (!dead2(nm0, nm1)) { cur[rk] = u8(c); dfs2(nm0, nm1, bmeta ^ bit); }
      }
      return;
    }
    while (best_av) {
      const u32 bit = best_av & -best_av; best_av ^= bit;
      const int c = ctz(bit); const auto& ak = ratk[c];
      const u64 nm0 = (m0 & ak.a0) | s0k, nm1 = (m1 & ak.a1) | s1k, nm2 = (m2 & ratk2[c]) | s2k;
      if (!dead3(nm0, nm1, nm2)) { cur[rk] = u8(c); dfs3(nm0, nm1, nm2, bmeta ^ bit); }
    }
  }

  void dfs2(u64 m0, u64 m1, u32 meta) {
    const SwarTbl* __restrict T = tbl;
    while (true) {
      u64 ns0, ns1;
      for (;;) {
        const u32 rem_cnt = meta >> 24;
        if (rem_cnt <= 3) {
          const u32 rem_cols = meta & 0x0FFFu;
          u32 ar = (meta >> 12) & 0x0FFFu;
          const int k0 = ctz(ar); ar &= ar - 1u;
          if (rem_cnt == 1) { cur[T->lane_to_row[k0]] = u8(ctz(lane2(k0, m0, m1))); record(); return; }
          const int k1 = ctz(ar); ar &= ar - 1u;
          if (rem_cnt == 2) { solveLeaf2(k0, k1, lane2(k0, m0, m1), lane2(k1, m0, m1), rem_cols); return; }
          const int k2 = ctz(ar);
          solveLeaf3(k0, k1, k2, lane2(k0, m0, m1), lane2(k1, m0, m1), lane2(k2, m0, m1), rem_cols);
          return;
        }
        ns0 = m0 & (m0 - kO); ns1 = m1 & (m1 - kO);
        const u64 s0 = (ns0 - kO) & kH, s1 = (ns1 - kO) & kH;
        if (!(s0 | s1)) break;
        const u64 sw = s1 ? s1 : s0, mw = s1 ? m1 : m0;
        const int loc = ctz64(sw) >> 4, lane = (s1 ? 4 : 0) + loc;
        const int c = ctz(u32(mw >> (loc * 16)));
        cur[T->lane_to_row[lane]] = u8(c);
        meta = (meta ^ ((1u << c) | (1u << (12 + lane)))) - (1u << 24);
        const auto& ak = T->t01[lane][c];
        m0 = (m0 & ak.a0) | T->set0[lane]; m1 = (m1 & ak.a1) | T->set1[lane];
        if (dead2(m0, m1)) return;
      }
      const u32 rem_cols = meta & 0x0FFFu;
      const u64 o = m0 | m1;
      const u32 o_lo = u32(o), o_hi = u32(o >> 32), o32 = o_lo | o_hi, o16 = (o32 | (o32 >> 16)) & 0x0FFFu;
      if (o16 != rem_cols) return;
      const u64 t = m0 & m1;
      const u32 t_lo = u32(t), t_hi = u32(t >> 32), t32 = t_lo | t_hi | (o_lo & o_hi);
      const u32 t16 = t32 | (t32 >> 16) | (o32 & (o32 >> 16));
      const u32 hidden = o16 & ~t16;
      if (hidden) {
        const int c = ctz(hidden);
        const u64 bcast = (1ULL << c) * kO, h1 = m1 & bcast, hw = h1 ? h1 : (m0 & bcast);
        const int lane = (h1 ? 4 : 0) + (ctz64(hw) >> 4);
        cur[T->lane_to_row[lane]] = u8(c);
        meta = (meta ^ ((1u << c) | (1u << (12 + lane)))) - (1u << 24);
        const auto& ak = T->t01[lane][c];
        m0 = (m0 & ak.a0) | T->set0[lane]; m1 = (m1 & ak.a1) | T->set1[lane];
        if (dead2(m0, m1)) return;
        continue;
      }
      const u64 ns1_2 = ns1 & (ns1 - kO), ns0_2 = ns0 & (ns0 - kO);
      const u64 p1 = (ns1_2 - kO) & kH, p0 = (ns0_2 - kO) & kH;
      int best_k = -1, pick_c = -1; u32 best_av = 0;
      if (p1) { int l = ctz64(p1) >> 4; best_k = 4 + l; best_av = u32(m1 >> (l * 16)) & 0x0FFFu; goto do_row2; }
      {
        const u32 th32 = (t_lo & o_hi) | (o_lo & t_hi);
        const u32 th16 = th32 | (th32 >> 16) | (t32 & (o32 >> 16)) | (o32 & (t32 >> 16));
        const u32 col2 = (t16 & ~th16) & 0x0FFFu, cm = col2 & T->mid_col_mask;
        if (cm) { u32 cc = col2 & T->center_col_mask; pick_c = ctz(cc ? cc : cm); goto do_col2; }
        if (p0) { int l = ctz64(p0) >> 4; best_k = l; best_av = u32(m0 >> (l * 16)) & 0x0FFFu; goto do_row2; }
        if (col2) { pick_c = ctz(col2); goto do_col2; }
      }
      branchHigh2(m0, m1, meta);
      return;
    do_row2: {
        const int rk = T->lane_to_row[best_k];
        const u32 bmeta = (meta ^ (1u << (12 + best_k))) - (1u << 24);
        const u64 s0k = T->set0[best_k], s1k = T->set1[best_k];
        const Atk2* ratk = T->t01[best_k];
        const u32 b0 = best_av & -best_av, b1 = best_av ^ b0;
        { const int c = ctz(b0); const auto& ak = ratk[c];
          const u64 nm0 = (m0 & ak.a0) | s0k, nm1 = (m1 & ak.a1) | s1k;
          if (!dead2(nm0, nm1)) { cur[rk] = u8(c); dfs2(nm0, nm1, bmeta ^ b0); } }
        { const int c = ctz(b1); const auto& ak = ratk[c];
          const u64 nm0 = (m0 & ak.a0) | s0k, nm1 = (m1 & ak.a1) | s1k;
          if (dead2(nm0, nm1)) return;
          cur[rk] = u8(c); m0 = nm0; m1 = nm1; meta = bmeta ^ b1; continue; }
      }
    do_col2: {
        const u32 bmeta = (meta ^ (1u << pick_c)) - (1u << 24);
        const u64 bcast = (1ULL << pick_c) * kO, h0 = m0 & bcast, h1 = m1 & bcast;
        const int l0 = h0 ? (ctz64(h0) >> 4) : (4 + (ctz64(h1) >> 4));
        const int l1 = h1 ? (4 + ((63 - clz64(h1)) >> 4)) : ((63 - clz64(h0)) >> 4);
        { const auto& ak = T->t01[l1][pick_c];
          const u64 nm0 = (m0 & ak.a0) | T->set0[l1], nm1 = (m1 & ak.a1) | T->set1[l1];
          if (!dead2(nm0, nm1)) { cur[T->lane_to_row[l1]] = u8(pick_c); dfs2(nm0, nm1, bmeta ^ (1u << (12 + l1))); } }
        { const auto& ak = T->t01[l0][pick_c];
          const u64 nm0 = (m0 & ak.a0) | T->set0[l0], nm1 = (m1 & ak.a1) | T->set1[l0];
          if (dead2(nm0, nm1)) return;
          cur[T->lane_to_row[l0]] = u8(pick_c); m0 = nm0; m1 = nm1; meta = bmeta ^ (1u << (12 + l0)); continue; }
      }
    }
  }

  void dfs3(u64 m0, u64 m1, u64 m2, u32 meta) {
    const SwarTbl* __restrict T = tbl;
    while (true) {
      u64 ns0, ns1, ns2;
      for (;;) {
        if ((meta & 0x00F00000u) == 0) { dfs2(m0, m1, meta); return; }
        const u32 rem_cnt = meta >> 24;
        if (rem_cnt <= 3) {
          const u32 rem_cols = meta & 0x0FFFu;
          u32 ar = (meta >> 12) & 0x0FFFu;
          const int k0 = ctz(ar); ar &= ar - 1u;
          if (rem_cnt == 1) { cur[T->lane_to_row[k0]] = u8(ctz(lane3(k0, m0, m1, m2))); record(); return; }
          const int k1 = ctz(ar); ar &= ar - 1u;
          if (rem_cnt == 2) { solveLeaf2(k0, k1, lane3(k0, m0, m1, m2), lane3(k1, m0, m1, m2), rem_cols); return; }
          const int k2 = ctz(ar);
          solveLeaf3(k0, k1, k2, lane3(k0, m0, m1, m2), lane3(k1, m0, m1, m2), lane3(k2, m0, m1, m2), rem_cols);
          return;
        }
        ns0 = m0 & (m0 - kO); ns1 = m1 & (m1 - kO); ns2 = m2 & (m2 - kO);
        const u64 s0 = (ns0 - kO) & kH, s1 = (ns1 - kO) & kH, s2 = (ns2 - kO) & kH;
        if (!(s0 | s1 | s2)) break;
        const u64 sw = s2 ? s2 : (s1 ? s1 : s0), mw = s2 ? m2 : (s1 ? m1 : m0);
        const int loc = ctz64(sw) >> 4, lane = (s2 ? 8 : (s1 ? 4 : 0)) + loc;
        const int c = ctz(u32(mw >> (loc * 16)));
        cur[T->lane_to_row[lane]] = u8(c);
        meta = (meta ^ ((1u << c) | (1u << (12 + lane)))) - (1u << 24);
        const auto& ak = T->t01[lane][c];
        m0 = (m0 & ak.a0) | T->set0[lane]; m1 = (m1 & ak.a1) | T->set1[lane]; m2 = (m2 & T->t2[lane][c]) | T->set2[lane];
        if (dead3(m0, m1, m2)) return;
      }
      const u32 rem_cols = meta & 0x0FFFu;
      const u64 o01 = m0 | m1, o = o01 | m2;
      const u32 o_lo = u32(o), o_hi = u32(o >> 32), o32 = o_lo | o_hi, o16 = (o32 | (o32 >> 16)) & 0x0FFFu;
      if (o16 != rem_cols) return;
      const u64 t01 = m0 & m1, t = t01 | (o01 & m2);
      const u32 t_lo = u32(t), t_hi = u32(t >> 32), t32 = t_lo | t_hi | (o_lo & o_hi);
      const u32 t16 = t32 | (t32 >> 16) | (o32 & (o32 >> 16));
      const u32 hidden = o16 & ~t16;
      if (hidden) {
        const int c = ctz(hidden);
        const u64 bcast = (1ULL << c) * kO, h2 = m2 & bcast, h1 = m1 & bcast;
        const u64 hw = h2 ? h2 : (h1 ? h1 : (m0 & bcast));
        const int lane = (h2 ? 8 : (h1 ? 4 : 0)) + (ctz64(hw) >> 4);
        cur[T->lane_to_row[lane]] = u8(c);
        meta = (meta ^ ((1u << c) | (1u << (12 + lane)))) - (1u << 24);
        const auto& ak = T->t01[lane][c];
        m0 = (m0 & ak.a0) | T->set0[lane]; m1 = (m1 & ak.a1) | T->set1[lane]; m2 = (m2 & T->t2[lane][c]) | T->set2[lane];
        if (dead3(m0, m1, m2)) return;
        continue;
      }
      const u64 ns2_2 = ns2 & (ns2 - kO), ns1_2 = ns1 & (ns1 - kO), ns0_2 = ns0 & (ns0 - kO);
      const u64 p2 = (ns2_2 - kO) & kH, p1 = (ns1_2 - kO) & kH, p0 = (ns0_2 - kO) & kH;
      int best_k = -1, pick_c = -1; u32 best_av = 0;
      if (p2) { int l = ctz64(p2) >> 4; best_k = 8 + l; best_av = u32(m2 >> (l * 16)) & 0x0FFFu; goto do_row2_3; }
      {
        const u64 th = t01 & m2;
        const u32 th32 = u32(th) | u32(th >> 32) | (t_lo & o_hi) | (o_lo & t_hi);
        const u32 th16 = th32 | (th32 >> 16) | (t32 & (o32 >> 16)) | (o32 & (t32 >> 16));
        const u32 col2 = (t16 & ~th16) & 0x0FFFu, cm = col2 & T->center_col_mask;
        if (cm) { pick_c = ctz(cm); goto do_col2_3; }
        if (p1) { int l = ctz64(p1) >> 4; best_k = 4 + l; best_av = u32(m1 >> (l * 16)) & 0x0FFFu; goto do_row2_3; }
        const u32 mm = col2 & T->mid_col_mask;
        if (mm) { pick_c = ctz(mm); goto do_col2_3; }
        if (p0) { int l = ctz64(p0) >> 4; best_k = l; best_av = u32(m0 >> (l * 16)) & 0x0FFFu; goto do_row2_3; }
        if (col2) { pick_c = ctz(col2); goto do_col2_3; }
      }
      branchHigh3(m0, m1, m2, meta);
      return;
    do_row2_3: {
        const int rk = T->lane_to_row[best_k];
        const u32 bmeta = (meta ^ (1u << (12 + best_k))) - (1u << 24);
        const u64 s0k = T->set0[best_k], s1k = T->set1[best_k], s2k = T->set2[best_k];
        const Atk2* ratk = T->t01[best_k];
        const u64* ratk2 = T->t2[best_k];
        const u32 b0 = best_av & -best_av, b1 = best_av ^ b0;
        if ((bmeta & 0x00F00000u) == 0) {
          { const int c = ctz(b0); const auto& ak = ratk[c];
            const u64 nm0 = (m0 & ak.a0) | s0k, nm1 = (m1 & ak.a1) | s1k;
            if (!dead2(nm0, nm1)) { cur[rk] = u8(c); dfs2(nm0, nm1, bmeta ^ b0); } }
          { const int c = ctz(b1); const auto& ak = ratk[c];
            const u64 nm0 = (m0 & ak.a0) | s0k, nm1 = (m1 & ak.a1) | s1k;
            if (!dead2(nm0, nm1)) { cur[rk] = u8(c); dfs2(nm0, nm1, bmeta ^ b1); } }
          return;
        }
        { const int c = ctz(b0); const auto& ak = ratk[c];
          const u64 nm0 = (m0 & ak.a0) | s0k, nm1 = (m1 & ak.a1) | s1k, nm2 = (m2 & ratk2[c]) | s2k;
          if (!dead3(nm0, nm1, nm2)) { cur[rk] = u8(c); dfs3(nm0, nm1, nm2, bmeta ^ b0); } }
        { const int c = ctz(b1); const auto& ak = ratk[c];
          const u64 nm0 = (m0 & ak.a0) | s0k, nm1 = (m1 & ak.a1) | s1k, nm2 = (m2 & ratk2[c]) | s2k;
          if (dead3(nm0, nm1, nm2)) return;
          cur[rk] = u8(c); m0 = nm0; m1 = nm1; m2 = nm2; meta = bmeta ^ b1; continue; }
      }
    do_col2_3: {
        const u32 bmeta = (meta ^ (1u << pick_c)) - (1u << 24);
        const u64 bcast = (1ULL << pick_c) * kO, h0 = m0 & bcast, h1 = m1 & bcast, h2 = m2 & bcast;
        const int l0 = h0 ? (ctz64(h0) >> 4) : (h1 ? (4 + (ctz64(h1) >> 4)) : (8 + (ctz64(h2) >> 4)));
        const int l1 = h2 ? (8 + ((63 - clz64(h2)) >> 4)) : (h1 ? (4 + ((63 - clz64(h1)) >> 4)) : ((63 - clz64(h0)) >> 4));
        { const auto& ak = T->t01[l1][pick_c];
          const u32 m_1 = bmeta ^ (1u << (12 + l1));
          const u64 nm0 = (m0 & ak.a0) | T->set0[l1], nm1 = (m1 & ak.a1) | T->set1[l1];
          if ((m_1 & 0x00F00000u) == 0) {
            if (!dead2(nm0, nm1)) { cur[T->lane_to_row[l1]] = u8(pick_c); dfs2(nm0, nm1, m_1); }
          } else {
            const u64 nm2 = (m2 & T->t2[l1][pick_c]) | T->set2[l1];
            if (!dead3(nm0, nm1, nm2)) { cur[T->lane_to_row[l1]] = u8(pick_c); dfs3(nm0, nm1, nm2, m_1); }
          }
        }
        { const auto& ak = T->t01[l0][pick_c];
          const u32 m_0 = bmeta ^ (1u << (12 + l0));
          const u64 nm0 = (m0 & ak.a0) | T->set0[l0], nm1 = (m1 & ak.a1) | T->set1[l0];
          if ((m_0 & 0x00F00000u) == 0) {
            if (!dead2(nm0, nm1)) { cur[T->lane_to_row[l0]] = u8(pick_c); dfs2(nm0, nm1, m_0); }
            return;
          }
          const u64 nm2 = (m2 & T->t2[l0][pick_c]) | T->set2[l0];
          if (dead3(nm0, nm1, nm2)) return;
          cur[T->lane_to_row[l0]] = u8(pick_c); m0 = nm0; m1 = nm1; m2 = nm2; meta = m_0; continue;
        }
      }
    }
  }
};

NI Sols solveD4Swar(int n) {
  const int n1 = n - 1;
  const int m = n - 1;
  const int half = n >> 1;
  const u32 full = (1u << n) - 1u;
  const u32 right_bit = 1u << n1;
  const u32 border = 1u | right_bit;
  const u32 no_border = full & ~border;

  SwarTbl tbl;
  {
    u8 rows[11];
    for (int i = 0; i < m; ++i) rows[i] = u8(i + 1);
    for (int i = 1; i < m; ++i) {
      const u8 kr = rows[i];
      const int kd = dctr(n, kr);
      int j = i - 1;
      while (j >= 0 && dctr(n, rows[j]) < kd) { rows[j + 1] = rows[j]; --j; }
      rows[j + 1] = kr;
    }
    const int m2c = m - 8;
    for (int i = 0; i < 4; ++i) { int r = rows[3 - i]; tbl.lane_to_row[i] = u8(r); tbl.row_to_lane[r] = u8(i); tbl.lane_dctr[i] = u8(dctr(n, r)); }
    for (int i = 0; i < 4; ++i) { int r = rows[7 - i]; tbl.lane_to_row[4 + i] = u8(r); tbl.row_to_lane[r] = u8(4 + i); tbl.lane_dctr[4 + i] = u8(dctr(n, r)); }
    for (int i = 0; i < m2c; ++i) { int r = rows[8 + m2c - 1 - i]; tbl.lane_to_row[8 + i] = u8(r); tbl.row_to_lane[r] = u8(8 + i); tbl.lane_dctr[8 + i] = u8(dctr(n, r)); }
    const int mg = n >> 2;
    tbl.center_col_mask = ((1u << (n - mg)) - 1u) ^ ((1u << mg) - 1u);
    tbl.mid_col_mask = ((1u << (n - 2)) - 1u) ^ 3u;
    for (int k = 0; k < m; ++k) {
      const int rk = tbl.lane_to_row[k];
      tbl.set0[k] = (k < 4) ? (kS16 << (k * 16)) : 0ULL;
      tbl.set1[k] = (k >= 4 && k < 8) ? (kS16 << ((k - 4) * 16)) : 0ULL;
      tbl.set2[k] = (k >= 8) ? (kS16 << ((k - 8) * 16)) : 0ULL;
      u8* dk = tbl.dist[k];
      for (int j = 0; j < m; ++j) dk[j] = u8(absd(tbl.lane_to_row[j], rk));
      for (int j = m; j < 12; ++j) dk[j] = 12;
      const u64 clr0 = (k < 4) ? ~(0xFFFFULL << (k * 16)) : ~0ULL;
      const u64 clr1 = (k >= 4 && k < 8) ? ~(0xFFFFULL << ((k - 4) * 16)) : ~0ULL;
      const u64 clr2 = (k >= 8) ? ~(0xFFFFULL << ((k - 8) * 16)) : ~0ULL;
      for (int c = 0; c < n; ++c) {
        const u32 b = 1u << c;
        tbl.t01[k][c].a0 = ~atk4(dk, b) & clr0;
        tbl.t01[k][c].a1 = ~atk4(dk + 4, b) & clr1;
        tbl.t2[k][c] = ~atk4(dk + 8, b) & clr2;
      }
    }
  }

  Sols res;
  res.reserve(n == 12 ? 14200u : (n == 11 ? 2680u : 724u));
  SwarCtx ctx;
  ctx.tbl = &tbl;
  ctx.res = &res;
  ctx.n = n;
  ctx.n1 = n1;

  // Branch 1: corner queen at (0, 0)
  ctx.check_canon = false;
  ctx.cur[0] = 0;
  const u32 active_all = (1u << m) - 1u;
  const u32 active_c0 = active_all ^ (1u << tbl.row_to_lane[1]);
  const u32 full_no1 = full & ~2u;
  for (int c1 = 2; c1 < n1; ++c1) {
    ctx.cur[1] = u8(c1);
    const u32 b1 = 1u << c1;
    u64 m0 = kAS, m1 = kAS, m2 = kAS;
    for (int r = 2; r < n; ++r) {
      const u32 rmask = (r <= c1) ? full_no1 : full;
      const int d1 = r - 1;
      const u32 av = rmask & ~(1u | (1u << r) | b1 | (b1 << d1) | (b1 >> d1));
      setLane(m0, m1, m2, tbl.row_to_lane[r], u64(av));
    }
    if (!dead3(m0, m1, m2)) {
      const u32 meta = (full ^ (1u | b1)) | (active_c0 << 12) | (u32(m - 1) << 24);
      if ((meta & 0x00F00000u) == 0) ctx.dfs2(m0, m1, meta);
      else ctx.dfs3(m0, m1, m2, meta);
    }
  }

  // Branch 2: no corner queen (c0 = 1 .. floor(n/2) - 1)
  ctx.check_canon = true;
  for (int c0 = 1; c0 < half; ++c0) {
    ctx.cur[0] = u8(c0);
    const u32 b0 = 1u << c0;
    const int r_last = n1 - c0;
    const u32 bot_forbid = ((1u << c0) - 1u) | (full ^ ((1u << (n - c0)) - 1u));
    const u32 bot_mask = full & ~bot_forbid;

    u64 m0 = kAS, m1 = kAS, m2 = kAS;
    for (int r = 1; r < n1; ++r) {
      u32 rmask = (r < c0 || r > r_last) ? no_border : full;
      if (c0 == 1 && r == 1) rmask &= ~right_bit;
      const u32 av = rmask & ~(b0 | (b0 << r) | (b0 >> r));
      setLane(m0, m1, m2, tbl.row_to_lane[r], u64(av));
    }
    setLane(m0, m1, m2, tbl.row_to_lane[n1], u64(bot_mask & ~(b0 | (b0 << n1) | (b0 >> n1))));
    if (!dead3(m0, m1, m2)) {
      const u32 meta = (full ^ b0) | (active_all << 12) | (u32(m) << 24);
      ctx.dfs3(m0, m1, m2, meta);
    }

    if (c0 == 1) {
      const int n_m2 = n - 2;
      ctx.cur[1] = u8(n1);
      ctx.cur[n_m2] = 0;
      ctx.cur[n1] = u8(n_m2);
      const u32 used4 = 1u | 2u | (1u << n_m2) | right_bit;
      u64 sm0 = kAS, sm1 = kAS, sm2 = kAS;
      for (int r = 2; r <= n - 3; ++r) {
        const u32 av = full & ~(used4 | (2u << r) | (right_bit >> (r - 1)) | (1u << (n_m2 - r)) | (1u << (r - 1)));
        setLane(sm0, sm1, sm2, tbl.row_to_lane[r], u64(av));
      }
      if (!dead3(sm0, sm1, sm2)) {
        const u32 act4 = active_all ^ (1u << tbl.row_to_lane[1]) ^ (1u << tbl.row_to_lane[n_m2]) ^ (1u << tbl.row_to_lane[n1]);
        const u32 meta4 = (full ^ used4) | (act4 << 12) | (u32(n - 4) << 24);
        if ((meta4 & 0x00F00000u) == 0) ctx.dfs2(sm0, sm1, meta4);
        else ctx.dfs3(sm0, sm1, sm2, meta4);
      }
    }
  }

  return res;
}

AI u32 bitrev12(u32 x) {
  x = ((x & 0x5555u) << 1) | ((x >> 1) & 0x5555u);
  x = ((x & 0x3333u) << 2) | ((x >> 2) & 0x3333u);
  x = ((x & 0x0F0Fu) << 4) | ((x >> 4) & 0x0F0Fu);
  return ((x & 0x00FFu) << 8 | (x >> 8)) >> 4;
}

AI u32 slice2(u32 d1, u32 d2) { return d1 ? (2u + d2) : (1u - d2); }

struct MHit { u32 pt, pb; };

AI void scanM(MHit* __restrict hits, int& nh, const u32* __restrict s_mask, const u16* __restrict s_idx,
              const u32* __restrict h_pack, u32 bm, int j, int is, int ie, u32 flags) {
  int i = is;
  for (; i + 3 < ie; i += 4) {
    const u32 a0 = bm & s_mask[i], a1 = bm & s_mask[i + 1], a2 = bm & s_mask[i + 2], a3 = bm & s_mask[i + 3];
    if (__builtin_expect(((a0 == 0) | (a1 == 0) | (a2 == 0) | (a3 == 0)) != 0, 0)) {
      const u32 pj = h_pack[s_idx[j]] | flags;
      if (!a0) hits[nh++] = {h_pack[s_idx[i]], pj};
      if (!a1) hits[nh++] = {h_pack[s_idx[i + 1]], pj};
      if (!a2) hits[nh++] = {h_pack[s_idx[i + 2]], pj};
      if (!a3) hits[nh++] = {h_pack[s_idx[i + 3]], pj};
    }
  }
  for (; i < ie; ++i)
    if (__builtin_expect(!(bm & s_mask[i]), 0)) hits[nh++] = {h_pack[s_idx[i]], h_pack[s_idx[j]] | flags};
}

// N = 12: 6+6 meet-in-the-middle (top half rows 0..5, bottom half mirrored), D4-reduced.
NI Sols solveMitm12() {
  constexpr u32 F = 0xFFFu;
  u16 col_id[4096];
  u16 active[924];
  {
    int nb = 0;
    u32 x = 0x3Fu;
    while (x <= F) {
      col_id[x] = u16(nb);
      active[nb] = u16(x);
      ++nb;
      const u32 u = x & -x, v = x + u;
      x = v + (((v ^ x) / u) >> 2);
    }
  }
  u16 scnt[924 * 4];
  u16 soff[924 * 4 + 1];
  for (int i = 0; i < 924 * 4; ++i) scnt[i] = 0;
  u32 s_mask[26432];
  u32 h_pack[26432];
  u16 s_idx[26432];
  {
    u32 h_mask[26432];
    u16 h_key[26432];
    int total_h = 0;
    for (int c0 = 0; c0 < 6; ++c0) {
      const u32 b0 = 1u << c0, c_0 = b0, l_0 = b0 << 1, r_0 = b0 >> 1, d_0 = b0;
      u32 a1 = F & ~(c_0 | l_0 | r_0);
      while (a1) {
        const u32 b1 = a1 & -a1; a1 ^= b1;
        const u32 c_1 = c_0 | b1, l_1 = (l_0 | b1) << 1, r_1 = (r_0 | b1) >> 1, d_1 = d_0 | (b1 << 1);
        const u32 p1 = u32(c0) | (u32(ctz(b1)) << 4);
        u32 a2 = F & ~(c_1 | l_1 | r_1);
        while (a2) {
          const u32 b2 = a2 & -a2; a2 ^= b2;
          const u32 c_2 = c_1 | b2, l_2 = (l_1 | b2) << 1, r_2 = (r_1 | b2) >> 1, d_2 = d_1 | (b2 << 2);
          const u32 p2 = p1 | (u32(ctz(b2)) << 8);
          u32 a3 = F & ~(c_2 | l_2 | r_2);
          while (a3) {
            const u32 b3 = a3 & -a3; a3 ^= b3;
            const u32 c_3 = c_2 | b3, l_3 = (l_2 | b3) << 1, r_3 = (r_2 | b3) >> 1, d_3 = d_2 | (b3 << 3);
            const u32 p3 = p2 | (u32(ctz(b3)) << 12);
            u32 a4 = F & ~(c_3 | l_3 | r_3);
            while (a4) {
              const u32 b4 = a4 & -a4; a4 ^= b4;
              const u32 c_4 = c_3 | b4, l_4 = (l_3 | b4) << 1, r_4 = (r_3 | b4) >> 1, d_4 = d_3 | (b4 << 4);
              const u32 p4 = p3 | (u32(ctz(b4)) << 16);
              const u32 d4_sh = d_4 >> 6;
              u32 a5 = F & ~(c_4 | l_4 | r_4);
              while (a5) {
                const u32 b5 = a5 & -a5; a5 ^= b5;
                const u32 d1_ov = d4_sh | (b5 >> 1);
                const u32 d2_rv = (l_4 | b5) & 0x7FFu;
                const u32 key = (u32(col_id[c_4 | b5]) << 2) | slice2((d1_ov >> 5) & 1u, (d2_rv >> 5) & 1u);
                h_mask[total_h] = d1_ov | (d2_rv << 11);
                h_pack[total_h] = p4 | (u32(ctz(b5)) << 20);
                h_key[total_h] = u16(key);
                ++scnt[key];
                ++total_h;
              }
            }
          }
        }
      }
    }
    u16 off = 0;
    for (int i = 0; i < 924 * 4; ++i) { soff[i] = off; off = u16(off + scnt[i]); }
    soff[924 * 4] = off;
    for (int i = 0; i < 924 * 4; ++i) scnt[i] = soff[i];
    for (int i = 0; i < total_h; ++i) {
      const int p = scnt[h_key[i]]++;
      s_mask[p] = h_mask[i];
      s_idx[p] = u16(i);
    }
  }

  u16 rev11[2048];
  rev11[0] = 0;
  for (int i = 1; i < 2048; ++i) rev11[i] = u16((rev11[i >> 1] >> 1) | ((i & 1) << 10));

  MHit hits[3600];
  int nh = 0;
  for (int id = 0; id < 924; ++id) {
    const u32 b = active[id], base = u32(id) << 2;
    const int l0 = soff[base], l1 = soff[base + 1], l2 = soff[base + 2], l3 = soff[base + 3], l4 = soff[base + 4];
    if (l0 == l4) continue;
    const u32 b1 = F ^ b;
    if (b < b1) {
      const u32 rb = u32(col_id[b1]) << 2;
      const int r0 = soff[rb], r1 = soff[rb + 1], r2 = soff[rb + 2], r3 = soff[rb + 3], r4 = soff[rb + 4];
      auto s1 = [&](int js, int je, int is, int ie) {
        if (is >= ie) return;
        for (int j = js; j < je; ++j) {
          const u32 m = s_mask[j];
          scanM(hits, nh, s_mask, s_idx, h_pack, ((m & 0x7FFu) << 11) | (m >> 11), j, is, ie, 0u);
        }
      };
      s1(r0, r1, l0, l2); s1(r1, r2, l0, l4); s1(r2, r3, l1, l3); s1(r3, r4, l1, l2);
    }
    const u32 b2 = F ^ bitrev12(b);
    if (b < b2) {
      const u32 rb = u32(col_id[b2]) << 2;
      const int r0 = soff[rb], r1 = soff[rb + 1], r2 = soff[rb + 2], r3 = soff[rb + 3], r4 = soff[rb + 4];
      auto s2 = [&](int js, int je, int is, int ie) {
        if (is >= ie) return;
        for (int j = js; j < je; ++j) {
          const u32 m = s_mask[j];
          scanM(hits, nh, s_mask, s_idx, h_pack, u32(rev11[m & 0x7FFu]) | (u32(rev11[m >> 11]) << 11), j, is, ie,
                0x80000000u);
        }
      };
      s2(r0, r1, l1, l3); s2(r1, r2, l0, l4); s2(r2, r3, l0, l2); s2(r3, r4, l1, l2);
    } else if (b == b2) {
      auto ss = [&](int js, int je, int is, int ie) {
        for (int j = js; j < je; ++j) {
          int s = is < j ? j : is;
          if (s >= ie) continue;
          const u32 m = s_mask[j], bm = u32(rev11[m & 0x7FFu]) | (u32(rev11[m >> 11]) << 11);
          if (s == j) {
            if (!(bm & s_mask[j])) {
              const u32 pj = h_pack[s_idx[j]];
              hits[nh++] = {pj, pj | 0xC0000000u};
            }
            ++s;
          }
          scanM(hits, nh, s_mask, s_idx, h_pack, bm, j, s, ie, 0x80000000u);
        }
      };
      ss(l0, l1, l1, l3); ss(l1, l2, l0, l4); ss(l2, l3, l0, l2); ss(l3, l4, l1, l2);
    }
  }

  Sols res;
  res.reserve(14200);
  for (int h = 0; h < nh; ++h) {
    const u32 pt = hits[h].pt, pr = hits[h].pb;
    const bool hflip = (pr & 0x80000000u) != 0;
    const bool only2 = (pr & 0x40000000u) != 0;
    int* d0 = res.emplace_back(12).data();
    int* d1 = res.emplace_back(12).data();
    if (!only2) {
      int* d2 = res.emplace_back(12).data();
      int* d3 = res.emplace_back(12).data();
      for (int r = 0; r < 6; ++r) {
        const int ct = int((pt >> (r * 4)) & 15u);
        int cb = int((pr >> (r * 4)) & 15u);
        if (hflip) cb = 11 - cb;
        d0[r] = ct;      d0[11 - r] = cb;
        d1[r] = 11 - ct; d1[11 - r] = 11 - cb;
        d2[r] = cb;      d2[11 - r] = ct;
        d3[r] = 11 - cb; d3[11 - r] = 11 - ct;
      }
    } else {
      for (int r = 0; r < 6; ++r) {
        const int ct = int((pt >> (r * 4)) & 15u);
        int cb = int((pr >> (r * 4)) & 15u);
        if (hflip) cb = 11 - cb;
        d0[r] = ct;      d0[11 - r] = cb;
        d1[r] = 11 - ct; d1[11 - r] = 11 - cb;
      }
    }
  }
  return res;
}

#undef AI
#undef NI

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
  if (n <= 0 || n > 12) return {};
  if (n <= 6) return solveSmall(n);
  if (n <= 9) return solveD4Small(n);
  return solveD4Swar(n);
}