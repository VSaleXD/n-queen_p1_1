#include <vector>
#include <string>
#include <utility>

using namespace std;

/**
 * Memverifikasi apakah susunan ratu pada `queens` valid untuk papan `grid` berukuran n x n.
 * - `grid[r][c] == '.'` : sel kosong
 * - `grid[r][c] == 'W'` : sel wall (memblokir serangan lurus/diagonal di antara dua ratu)
 * - `queens`            : daftar koordinat (baris, kolom) ratu yang ditempatkan (0-indexed)
 */
bool isValidWalledBoard(int n, const vector<string>& grid, const vector<pair<int, int>>& queens) {
    if (static_cast<int>(grid.size()) != n) return false;
    for (int r = 0; r < n; ++r) {
        if (static_cast<int>(grid[r].size()) != n) return false;
    }

    // Penanda posisi ratu pada papan
    vector<vector<bool>> hasQueen(n, vector<bool>(n, false));

    for (const auto& q : queens) {
        int r = q.first;
        int c = q.second;

        // 1. Cek batas papan
        if (r < 0 || r >= n || c < 0 || c >= n) {
            return false;
        }
        // 2. Cek apakah diletakkan di atas wall
        if (grid[r][c] == 'W') {
            return false;
        }
        // 3. Cek apakah ada dua ratu di sel yang sama (duplikat koordinat)
        if (hasQueen[r][c]) {
            return false;
        }
        hasQueen[r][c] = true;
    }

    // 8 arah serangan ratu (ortogonal + diagonal)
    constexpr int dr[8] = {-1, -1, -1,  0, 0,  1, 1, 1};
    constexpr int dc[8] = {-1,  0,  1, -1, 1, -1, 0, 1};

    // 4. Cek saling serang antar ratu
    for (const auto& q : queens) {
        int r = q.first;
        int c = q.second;

        for (int dir = 0; dir < 8; ++dir) {
            int nr = r + dr[dir];
            int nc = c + dc[dir];

            while (nr >= 0 && nr < n && nc >= 0 && nc < n) {
                if (grid[nr][nc] == 'W') {
                    // Wall memblokir serangan pada garis/diagonal ini
                    break;
                }
                if (hasQueen[nr][nc]) {
                    // Bertemu ratu lain tanpa terhalang wall -> TIDAK VALID
                    return false;
                }
                nr += dr[dir];
                nc += dc[dir];
            }
        }
    }

    return true;
}