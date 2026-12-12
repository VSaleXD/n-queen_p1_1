#include <vector>

static void backtrack(int n, int row, int cols, int d1, int d2,
                      std::vector<int>& pos,
                      std::vector<std::vector<int>>& res) {
    if (row == n) {
        res.push_back(pos);
        return;
    }
    int full = (1 << n) - 1;
    int avail = full & ~(cols | d1 | d2);   // bit 1 = kolom yang aman
    while (avail) {
        int bit = avail & -avail;           // ambil bit terendah
        avail ^= bit;
        pos[row] = __builtin_ctz(bit);      // indeks kolom dari bit
        backtrack(n, row + 1,
                  cols | bit,
                  ((d1 | bit) << 1) & full,
                  (d2 | bit) >> 1,
                  pos, res);
    }
}

std::vector<std::vector<int>> solveNQueens(int n) {
    std::vector<std::vector<int>> res;
    if (n <= 0) return res;
    std::vector<int> pos(n);
    backtrack(n, 0, 0, 0, 0, pos, res);
    return res;
}