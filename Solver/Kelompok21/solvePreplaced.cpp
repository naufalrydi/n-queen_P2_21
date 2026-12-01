#include "nqueens.h"

static void cari(int n, int baris, unsigned kol, unsigned d1, unsigned d2,
                 std::vector<int>& posisi,
                 std::vector<std::vector<int>>& hasil) {
    if (baris == n) {
        hasil.push_back(posisi);
        return;
    }

    if (posisi[baris] != -1) {
        cari(n, baris + 1, kol, d1, d2, posisi, hasil);
        return;
    }

    unsigned semua = (1u << n) - 1;

    unsigned blokir = kol | (d1 >> (n - 1 - baris)) | (d2 >> baris);
    unsigned boleh = semua & ~blokir;

    for (int c = 0; c < n; c++) {
        if (!((boleh >> c) & 1u)) continue;

        posisi[baris] = c;
        cari(n, baris + 1,
             kol | (1u << c),
             d1 | (1u << (c - baris + n - 1)),
             d2 | (1u << (baris + c)),
             posisi, hasil);
        posisi[baris] = -1;
    }
}

std::vector<std::vector<int>> solvePreplaced(int n, const std::vector<std::pair<int, int>>& pre) {
    std::vector<std::vector<int>> hasil;
    if (n <= 0 || n > 16) return hasil;

    std::vector<int> posisi(n, -1);
    unsigned kol = 0, d1 = 0, d2 = 0;

    for (size_t i = 0; i < pre.size(); i++) {
        int r = pre[i].first;
        int c = pre[i].second;

        if (r < 0 || r >= n || c < 0 || c >= n) return hasil;

        unsigned bitD1 = 1u << (c - r + n - 1);
        unsigned bitD2 = 1u << (r + c);

        if (posisi[r] != -1 || (kol >> c & 1u) || (d1 & bitD1) || (d2 & bitD2))
            return hasil;

        posisi[r] = c;
        kol |= 1u << c;
        d1 |= bitD1;
        d2 |= bitD2;
    }

    cari(n, 0, kol, d1, d2, posisi, hasil);
    return hasil;
}
