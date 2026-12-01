#include "nqueens.h"

void cariSolusi(int baris, int n, const std::vector<std::string>& grid,
                std::vector<int>& kolomRatu,
                std::vector<int>& kolomDipakai,
                std::vector<int>& diagKiri,
                std::vector<int>& diagKanan,
                std::vector<std::vector<int>>& hasil) {
    if (baris == n) {
        hasil.push_back(kolomRatu);
        return;
    }

    for (int kolom = 0; kolom < n; kolom++) {
        if (grid[baris][kolom] == 'H' ||
            kolomDipakai[kolom] ||
            diagKiri[baris + kolom] ||
            diagKanan[baris - kolom + n - 1]) {
            continue;
        }

        kolomRatu[baris] = kolom;
        kolomDipakai[kolom] = 1;
        diagKiri[baris + kolom] = 1;
        diagKanan[baris - kolom + n - 1] = 1;

        cariSolusi(baris + 1, n, grid, kolomRatu, kolomDipakai, diagKiri, diagKanan, hasil);

        kolomDipakai[kolom] = 0;
        diagKiri[baris + kolom] = 0;
        diagKanan[baris - kolom + n - 1] = 0;
    }
}

std::vector<std::vector<int>> solveHoles(int n, const std::vector<std::string>& grid) {
    std::vector<std::vector<int>> hasil;
    if (n <= 0) return hasil;

    hasil.reserve(1024);

    std::vector<int> kolomRatu(n, 0);
    std::vector<int> kolomDipakai(n, 0);
    std::vector<int> diagKiri(2 * n - 1, 0);
    std::vector<int> diagKanan(2 * n - 1, 0);

    cariSolusi(0, n, grid, kolomRatu, kolomDipakai, diagKiri, diagKanan, hasil);

    return hasil;
}
