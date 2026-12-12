#include <vector>
#include <cstdint>
#include <algorithm>

using namespace std;

/**
 * Memverifikasi satu konfigurasi papan Normal N-Queens dalam waktu O(N).
 * Format `board`: vector<int> berukuran n, board[r] = kolom ratu di baris r (0-indexed).
 */
bool isValidNQueensBoard(int n, const vector<int>& board) {
    if (static_cast<int>(board.size()) != n) return false;

    uint32_t cols = 0;
    uint32_t d1 = 0; // r - c + (n - 1)
    uint32_t d2 = 0; // r + c

    for (int r = 0; r < n; ++r) {
        int c = board[r];
        if (c < 0 || c >= n) return false;

        uint32_t colBit = 1U << c;
        uint32_t d1Bit  = 1U << (r - c + n - 1);
        uint32_t d2Bit  = 1U << (r + c);

        if ((cols & colBit) || (d1 & d1Bit) || (d2 & d2Bit)) {
            return false;
        }

        cols |= colBit;
        d1   |= d1Bit;
        d2   |= d2Bit;
    }
    return true;
}


bool verifyAllNQueensSolutions(int n, const vector<vector<int>>& solutions) {
    // Jumlah solusi eksak Normal N-Queens untuk n = 1..12 (indeks 0 tidak dipakai)
    constexpr size_t kExpectedCount[13] = {
        0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200
    };

    if (n >= 1 && n <= 12) {
        if (solutions.size() != kExpectedCount[n]) {
            return false;
        }
    }

    vector<uint64_t> encodedBoards;
    encodedBoards.reserve(solutions.size());

    for (const auto& board : solutions) {
        if (!isValidNQueensBoard(n, board)) {
            return false;
        }

        // Kemas seluruh papan ke dalam 1 uint64_t (4 bit per baris, cukup untuk n <= 16)
        uint64_t packed = 0;
        for (int r = 0; r < n; ++r) {
            packed = (packed << 4) | static_cast<uint64_t>(board[r] & 0xF);
        }
        encodedBoards.push_back(packed);
    }

    // Pastikan tidak ada duplikat solusi
    sort(encodedBoards.begin(), encodedBoards.end());
    for (size_t i = 1; i < encodedBoards.size(); ++i) {
        if (encodedBoards[i] == encodedBoards[i - 1]) {
            return false;
        }
    }

    return true;
}