#include "nqueens.h"
#include <vector>
#include <string>
#include <utility>
#include <deque>
using namespace std;

namespace {
typedef unsigned int u32;
const int MX = 16;              // ukuran papan maksimum yang didukung
const int MEMO_START = 20000;   // memo baru aktif setelah sekian node (kasus kecil tidak kena overhead)
const int MEMO_THRESH = 32;     // simpan keadaan hanya bila sub-pohonnya >= sekian node
const int MEMO_CHECK = 70000;   // tiap sekian pencarian tabel, periksa apakah memo berguna
const int MEMO_MINHIT = 100;    // matikan memo bila yang berhasil dipakai < 1/100
const int MEMO_MAXBITS = 20;    // tabel maksimum 2^20 slot

inline int popcnt(u32 x) {
    x = x - ((x >> 1) & 0x55555555u);
    x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
    x = (x + (x >> 4)) & 0x0F0F0F0Fu;
    return (int)((x * 0x01010101u) >> 24);
}

inline int bitIndex(u32 single) { return popcnt(single - 1); }
struct Solver {
    int N;                                
    u32 freeM[MX + 2];                    
    u32 spanC[MX + 2], span1[MX + 2], span2[MX + 2];   
    int colSuf[MX + 2], d1Suf[MX + 2], d2Suf[MX + 2];  
    int segCnt[MX + 2];                   
    int segBase[MX + 2];                  
    u32 segMask[MX + 2][MX];               
    int totalSeg;                         
    int best;                              
    int need;                              
    u32 cur[MX * MX + 1];                  
    deque<unsigned char> buf;           
    long long nodeCount;                   
    long long lookups, hits;               
    bool memoOff;                          
    vector<unsigned long long> tk;         
    vector<signed char> tv;                
    int tbits; size_t tcount;

    void prepare(int n, const vector<string>& grid) {
        N = n;
        for (int r = 0; r <= n + 1; r++) {
            freeM[r] = spanC[r] = span1[r] = span2[r] = 0;
            colSuf[r] = d1Suf[r] = d2Suf[r] = 0;
            segCnt[r] = segBase[r] = 0;
        }
        for (int r = 0; r < n; r++) {
            u32 f = 0;
            for (int c = 0; c < n; c++)
                if (grid[r][c] != 'W') f |= (1u << c);
            freeM[r] = f;
        }
        u32 full = (1u << n) - 1;
        totalSeg = 0;
        for (int r = 0; r < n; r++) {
            segBase[r] = totalSeg;
            int k = 0, c = 0;
            while (c < n) {                               
                if (!((freeM[r] >> c) & 1u)) { c++; continue; }
                u32 m = 0;
                while (c < n && ((freeM[r] >> c) & 1u)) { m |= (1u << c); c++; }
                segMask[r][k++] = m;
            }
            segCnt[r] = k;
            totalSeg += k;
            if (r > 0) {                                  
                spanC[r] = freeM[r] & freeM[r - 1];
                span1[r] = freeM[r] & ((freeM[r - 1] << 1) & full);
                span2[r] = freeM[r] & (freeM[r - 1] >> 1);
            }
        }
        for (int r = n - 1; r >= 0; r--) {
            colSuf[r] = colSuf[r + 1] + popcnt(freeM[r] & ~spanC[r]);
            d1Suf[r] = d1Suf[r + 1] + popcnt(freeM[r] & ~span1[r]);
            d2Suf[r] = d2Suf[r + 1] + popcnt(freeM[r] & ~span2[r]);
        }
        best = 0;
        need = 0;
        buf.clear();
        nodeCount = 0;
        lookups = 0;
        hits = 0;
        memoOff = false;
        tbits = 12;
        tcount = 0;
    }


    static unsigned long long makeKey(int r, u32 col, u32 d1, u32 d2) {
        return ((unsigned long long)(r + 1) << 48) | ((unsigned long long)col << 32) |
               ((unsigned long long)d1 << 16) | (unsigned long long)d2;
    }
    size_t slotOf(unsigned long long key) const {
        return (size_t)((key * 0x9E3779B97F4A7C15ull) >> (64 - tbits));
    }
    int lookup(unsigned long long key) const {            
        if (tk.empty()) return -1;
        size_t mask = tk.size() - 1;
        size_t i = slotOf(key);
        while (tk[i] != 0) {
            if (tk[i] == key) return tv[i];
            i = (i + 1) & mask;
        }
        return -1;
    }
    void grow() {                                         
        vector<unsigned long long> ok;
        vector<signed char> ov;
        ok.swap(tk);
        ov.swap(tv);
        tbits++;
        tk.assign((size_t)1 << tbits, 0);
        tv.assign((size_t)1 << tbits, 0);
        size_t mask = tk.size() - 1;
        for (size_t j = 0; j < ok.size(); j++)
            if (ok[j] != 0) {
                size_t i = slotOf(ok[j]);
                while (tk[i] != 0) i = (i + 1) & mask;
                tk[i] = ok[j];
                tv[i] = ov[j];
            }
    }
    void store(unsigned long long key, int rel) {
        if (rel > 100) return;
        if (tk.empty()) {
            tbits = 12;
            tk.assign((size_t)1 << tbits, 0);
            tv.assign((size_t)1 << tbits, 0);
            tcount = 0;
        }
        size_t mask = tk.size() - 1;
        size_t i = slotOf(key);
        while (tk[i] != 0) {
            if (tk[i] == key) {                          
                if (rel < tv[i]) tv[i] = (signed char)rel;
                return;
            }
            i = (i + 1) & mask;
        }
        if ((tcount + 1) * 2 > tk.size()) {
            if (tbits >= MEMO_MAXBITS) return;
            grow();
            mask = tk.size() - 1;
            i = slotOf(key);
            while (tk[i] != 0) i = (i + 1) & mask;
        }
        tk[i] = key;
        tv[i] = (signed char)rel;
        tcount++;
    }

    void saveBoard(int cnt) {
        for (int i = 0; i < cnt; i++)
            buf.push_back((unsigned char)((cur[i] >> 16) * 16 + bitIndex(cur[i] & 0xFFFFu)));
    }

    int dfs(int r, int k, u32 col, u32 d1, u32 d2, u32 q, int cnt) {
        nodeCount++;

       
        while (r < N && k == segCnt[r]) {
            int nr = r + 1;
            if (nr == N) { r = N; break; }
            u32 f = freeM[nr];
            col = (col | q) & f;
            d1 = ((d1 | q) << 1) & f;
            d2 = ((d2 | q) >> 1) & f;
            q = 0; r = nr; k = 0;
        }

    
        if (r == N) {
            if (cnt > best) { best = cnt; need = cnt; buf.clear(); }
            if (cnt == best && cnt > 0) saveBoard(cnt);
            return cnt;
        }

        // 3) memo: awal baris = "keadaan" yang bisa muncul berulang
        const bool boundary = (k == 0);
        const bool useMemo = boundary && !memoOff && nodeCount > MEMO_START;
        unsigned long long key = 0;
        long long startNodes = nodeCount;
        if (useMemo) {
            key = makeKey(r, col, d1, d2);
            int u = lookup(key);
            lookups++;
            if (u >= 0 && cnt + u < need) {               // terbukti tidak bisa mencapai 'need'
                hits++;
                return -1;
            }
            if (lookups >= MEMO_CHECK) {                  // memo jarang berguna -> matikan
                if (hits * MEMO_MINHIT < lookups) memoOff = true;
                lookups = 0;
                hits = 0;
            }
        }

        int pq = popcnt(q);
        int ub = totalSeg - (segBase[r] + k);
        int t = colSuf[r] + popcnt(spanC[r] & ~col) - pq;
        if (t < ub) ub = t;
        t = d1Suf[r] + popcnt(span1[r] & ~d1) - pq;
        if (t < ub) ub = t;
        t = d2Suf[r] + popcnt(span2[r] & ~d2) - pq;
        if (t < ub) ub = t;
        if (cnt + ub < need) return -1;
.
        {
            int sum = 0;
            u32 dead = col | d1 | d2;
            for (int j = k; j < segCnt[r]; j++)
                if (segMask[r][j] & ~dead) sum++;
            u32 c = col | q, a = d1 | q, b = d2 | q;
            for (int rr = r + 1; rr < N && sum < ub; rr++) {
                u32 f = freeM[rr];
                c &= f; a = (a << 1) & f; b = (b >> 1) & f;
                u32 al = f & ~(c | a | b);
                if (al)
                    for (int j = 0; j < segCnt[rr]; j++)
                        if (segMask[rr][j] & al) sum++;
            }
            if (sum < ub) ub = sum;
            if (cnt + ub < need) return -1;
        }

        int leafmax = -1;
        const int remAfter = totalSeg - (segBase[r] + k + 1);   // segmen baris yang tersisa setelah ini
        u32 av = segMask[r][k] & ~(col | d1 | d2);              // sel aman pada segmen ini
        if (cnt + 1 + remAfter < need) av = 0;                  // menaruh ratu pun tidak akan cukup
        while (av) {
            u32 b = av & (0u - av);                             // ambil bit terendah (sel berikutnya)
            av ^= b;
            cur[cnt] = ((u32)r << 16) | b;
            int v = dfs(r, k + 1, col, d1, d2, q | b, cnt + 1);
            if (v > leafmax) leafmax = v;
            if (cnt + 1 + remAfter < need) break;               // 'need' naik di tengah jalan
        }
        if (cnt + remAfter >= need) {                           // mengosongkan segmen masih mungkin
            int v = dfs(r, k + 1, col, d1, d2, q, cnt);
            if (v > leafmax) leafmax = v;
        }

        // 6) simpan hasil ke memo: cabang yang dipangkas <= need-1, daun yang dicapai <= leafmax
        if (useMemo && nodeCount - startNodes >= MEMO_THRESH) {
            int total = leafmax > need - 1 ? leafmax : need - 1;
            int rel = total - cnt;
            if (rel < 0) rel = 0;
            store(key, rel);
        }
        return leafmax;
    }
};

void orient(int n, const vector<string>& g, int t, vector<string>& o) {
    o.assign(n, string(n, '.'));
    for (int r = 0; r < n; r++)
        for (int c = 0; c < n; c++) {
            int rr = r, cc = c;
            if (t & 1) cc = n - 1 - cc;                 // cermin kiri-kanan
            if (t & 2) rr = n - 1 - rr;                 // cermin atas-bawah
            if (t & 4) { int x = rr; rr = cc; cc = x; } // transpos (tukar baris-kolom)
            o[rr][cc] = g[r][c];
        }
}

double topHeaviness(int n, const vector<string>& h) {
    double sm = 0, st = 0;
    for (int r = 0; r < n; r++) {
        int seg = 0;
        for (int c = 0; c < n; c++)
            if (h[r][c] != 'W' && (c == 0 || h[r][c - 1] == 'W')) seg++;   // awal segmen
        sm += seg * (double)(n - 1 - r);
        st += seg;
    }
    return st < 1 ? 0 : sm / st;                        // makin besar = makin banyak segmen di atas
}

} // namespace

vector<vector<pair<int, int>>> solveWalled(int n, const vector<string>& grid) {
    // pilih orientasi terbaik dari 8 kemungkinan (seri -> orientasi asli)
    int bt = 0;
    double bs = -1e300;
    vector<string> h, hb;
    for (int t = 0; t < 8; t++) {
        orient(n, grid, t, h);
        double sc = topHeaviness(n, h);
        if (sc > bs + 1e-9) { bs = sc; bt = t; hb = h; }
    }

    Solver S;
    S.prepare(n, hb);
    S.dfs(0, 0, 0, 0, 0, 0, 0);

    vector<vector<pair<int, int>>> result;
    int K = S.best;
    if (K == 0) return result;
    size_t m = S.buf.size() / K;
    result.reserve(m);
    for (size_t i = 0; i < m; i++) {
        vector<pair<int, int>> b;
        b.reserve(K);
        for (int j = 0; j < K; j++) {
            unsigned char v = S.buf.front();
            S.buf.pop_front();
            int rr = v >> 4, cc = v & 15;
            if (bt & 4) { int x = rr; rr = cc; cc = x; }
            if (bt & 2) rr = n - 1 - rr;
            if (bt & 1) cc = n - 1 - cc;
            b.push_back(make_pair(rr, cc));
        }
        result.push_back(std::move(b));
    }
    return result;
}
