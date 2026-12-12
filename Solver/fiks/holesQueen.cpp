#include "nqueens.h"

#include <string>
#include <utility>
#include <vector>

namespace {

inline int bitIndex(unsigned int singleBit) {
    return __builtin_ctz(singleBit);
}

struct HolesSolver {
    int n;
    bool mirror;
    unsigned int allowed[32];
    unsigned int boardBit[32];
    std::vector<std::vector<int>> solutions;

    void emit() {
        int sol[32];
        for (int r = 0; r < n; ++r)
            sol[r] = bitIndex(boardBit[r]);

        solutions.emplace_back(sol, sol + n);

        if (mirror) {
            for (int r = 0; r < n; ++r)
                sol[r] = (n - 1) - sol[r];
            solutions.emplace_back(sol, sol + n);
        }
    }

    inline unsigned int availAt(int r, unsigned int cols,
                                unsigned int diag1, unsigned int diag2) const {
        return allowed[r] & ~(cols | (diag1 >> ((n - 1) - r)) | (diag2 >> r));
    }

    void dfs(unsigned int freeRows, unsigned int cols,
             unsigned int diag1, unsigned int diag2) {

        if ((freeRows & (freeRows - 1u)) == 0u) {
            const int r = __builtin_ctz(freeRows);
            const unsigned int a = availAt(r, cols, diag1, diag2);
            if (a) {
                boardBit[r] = a;
                emit();
            }
            return;
        }

        int bestRow = -1;
        int bestCnt = 64;
        unsigned int bestAvail = 0u;

        for (unsigned int f = freeRows; f; f &= f - 1u) {
            const int r = __builtin_ctz(f);
            const unsigned int a = availAt(r, cols, diag1, diag2);
            if (!a) return;             
            const int k = __builtin_popcount(a);
            if (k < bestCnt) {
                bestCnt = k;
                bestRow = r;
                bestAvail = a;
            }
        }

        const int s1 = (n - 1) - bestRow;
        const unsigned int rest = freeRows & ~(1u << bestRow);

        while (bestAvail) {
            const unsigned int bit = bestAvail & (~bestAvail + 1u);
            bestAvail &= (bestAvail - 1u);

            boardBit[bestRow] = bit;
            dfs(rest, cols | bit, diag1 | (bit << s1), diag2 | (bit << bestRow));
        }
    }

    void solveRoot() {
        const unsigned int all = (n >= 32) ? 0xFFFFFFFFu : ((1u << n) - 1u);

        int bestRow = 0;
        int bestCnt = 64;
        for (int r = 0; r < n; ++r) {
            const int k = __builtin_popcount(allowed[r]);
            if (k < bestCnt) {
                bestCnt = k;
                bestRow = r;
            }
        }

        const int r = bestRow;
        const int s1 = (n - 1) - r;
        const unsigned int rest = all & ~(1u << r);
        const unsigned int avail = allowed[r];

        if (mirror) {
            unsigned int a = avail & ((1u << (n / 2)) - 1u);
            while (a) {
                const unsigned int bit = a & (~a + 1u);
                a &= (a - 1u);
                boardBit[r] = bit;
                dfs(rest, bit, bit << s1, bit << r);
            }

            if ((n & 1) && (avail & (1u << (n / 2)))) {
                const unsigned int mid = 1u << (n / 2);
                mirror = false;
                boardBit[r] = mid;
                dfs(rest, mid, mid << s1, mid << r);
                mirror = true;
            }
        } else {
            unsigned int a = avail;
            while (a) {
                const unsigned int bit = a & (~a + 1u);
                a &= (a - 1u);
                boardBit[r] = bit;
                dfs(rest, bit, bit << s1, bit << r);
            }
        }
    }
};

} // namespace

std::vector<std::vector<int>> solveHoles(
    int n,
    const std::vector<std::string>& grid
) {
    if (n <= 0 || static_cast<int>(grid.size()) < n) {
        return {};
    }

    HolesSolver solver;
    solver.n = n;

    const unsigned int fullMask = (1u << n) - 1u;
    unsigned int allColsMask = 0u;
    bool symmetric = true;

    for (int r = 0; r < n; ++r) {
        unsigned int mask = 0u;
        const std::string& rowStr = grid[r];

        for (int c = 0; c < n; ++c) {
            if (rowStr[c] != 'H')
                mask |= (1u << c);

            if ((rowStr[c] == 'H') != (rowStr[n - 1 - c] == 'H'))
                symmetric = false;
        }

        if (mask == 0u)
            return {};

        solver.allowed[r] = mask;
        allColsMask |= mask;
    }

    if (allColsMask != fullMask)
        return {};

    if (n == 1)
        return {{0}};

    solver.mirror = symmetric;
    solver.solveRoot();

    return std::move(solver.solutions);
}
