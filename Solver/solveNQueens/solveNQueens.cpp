#include "nqueens.h"

namespace {

template <int N>
struct Solver {
    static constexpr unsigned FULL = (1u << N) - 1;
    int cur[N];
    std::vector<std::vector<int>>* out;
    bool mir;

    inline void emit() {
        out->emplace_back(cur, cur + N);
        if (mir) {
            int m[N];
            for (int i = 0; i < N; i++) m[i] = N - 1 - cur[i];
            out->emplace_back(m, m + N);
        }
    }

    template <int R>
    void dfs(unsigned cols, unsigned ld, unsigned rd) {
        unsigned avail = FULL & ~(cols | ld | rd);
        if constexpr (R == N - 2) {
            while (avail) {
                unsigned b = avail & (0u - avail);
                avail ^= b;
                unsigned last = FULL & ~((cols | b) | (((ld | b) << 1) & FULL) | ((rd | b) >> 1));
                if (last) {
                    cur[R]     = __builtin_ctz(b);
                    cur[R + 1] = __builtin_ctz(last);
                    emit();
                }
            }
        } else {
            while (avail) {
                unsigned b = avail & (0u - avail);
                avail ^= b;
                cur[R] = __builtin_ctz(b);
                dfs<R + 1>(cols | b, ((ld | b) << 1) & FULL, (rd | b) >> 1);
            }
        }
    }

    void run(std::vector<std::vector<int>>& res) {
        out = &res;
        mir = true;
        for (int c = 0; c < N / 2; c++) {
            unsigned b = 1u << c;
            cur[0] = c;
            dfs<1>(b, (b << 1) & FULL, b >> 1);
        }
        if (N & 1) {
            mir = false;
            unsigned b = 1u << (N / 2);
            cur[0] = N / 2;
            dfs<1>(b, (b << 1) & FULL, b >> 1);
        }
    }
};

template <int N>
void go(std::vector<std::vector<int>>& res) {
    Solver<N> s;
    s.run(res);
}

} 

std::vector<std::vector<int>> solveNQueens(int n) {
    std::vector<std::vector<int>> res;
    if (n <= 0) return res;
    if (n == 1) { res.push_back({0}); return res; }
    if (n < 4) return res;

    static const size_t cnt[16] = {0, 1, 0, 0, 2, 10, 4, 40, 92, 352,
                                   724, 2680, 14200, 73712, 365596, 2279184};
    if (n <= 15) res.reserve(cnt[n]);

    switch (n) {
        case 4:  go<4>(res);  break;
        case 5:  go<5>(res);  break;
        case 6:  go<6>(res);  break;
        case 7:  go<7>(res);  break;
        case 8:  go<8>(res);  break;
        case 9:  go<9>(res);  break;
        case 10: go<10>(res); break;
        case 11: go<11>(res); break;
        case 12: go<12>(res); break;
        case 13: go<13>(res); break;
        case 14: go<14>(res); break;
        case 15: go<15>(res); break;
        case 16: go<16>(res); break;
        default: break;
    }
    return res;
}
