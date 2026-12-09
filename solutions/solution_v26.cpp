// ICPC 2026 Online Challenge 2 - Problem A: Multi-Agent Collaboration Routing
// v26 = v25 search (directed moves, incremental O(1) deltas, knee schedule) with the
// following hardening / cleanup. The effective move mix is unchanged from v25.
//
//  1. Move mix is now ONE explicit table (per-10000 thresholds below) whose values equal
//     v25's *effective* mix: pred 15%, succ 30%, insert/segment 35.75%, swap 11%,
//     or-opt 2.75%, directed segment 5.5%. (v25's comment claimed 15/30/20/20/5/10.)
//  2. The five copy-pasted shift planners are merged into planShift / planMoveTo /
//     placeBefore / placeAfter (a single-element directed insert is just len = 1).
//  3. Time is measured in PROCESS CPU TIME (what Codeforces bills), with a wall-clock guard.
//     v25 used wall time, so descheduled runs lost iterations and results were noisy.
//     Set USE_CPU_TIMER 0 to go back to pure wall time.
//  4. Stronger interval propagation: lo[v] >= #ancestors, hi[u] <= n-1-#descendants
//     (implied constraints, so no valid order is ever excluded).
//  5. Feasibility is retried with a longer phase-1 if the first pass ends over budget.
//  6. Output is validated against the ORIGINAL constraints before printing; if the best
//     state were ever invalid, fall back to the first-feasible snapshot / current / initial.
//  7. n <= 9 is solved exactly by DFS (SA is pointless there and wastes 4 s).
//  8. Optional stderr stats with -DLOCAL_DEBUG (never enabled in the submission).

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#ifdef _WIN32
#include <windows.h>
#endif
#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

static const int MAXN = 500;

// ---------- tunables ----------
#ifndef USE_CPU_TIMER
#define USE_CPU_TIMER 1
#endif
static const double TIME_LIMIT   = 4.2;   // CPU seconds for the whole run (limit is 5 s)
static const double WALL_GUARD   = 4.7;   // hard wall-clock stop (only matters if the box is overloaded)
static const double PHASE1_CAP   = 1.5;   // first attempt to reach feasibility
static const double PHASE1_EXT   = 3.2;   // second attempt if still over budget
static const double TEMP_START_F    = 0.5;
static const double TEMP_FAST_END_F = 0.01;
static const double TEMP_KNEE_F     = 0.05;
static const double TEMP_END_F      = 0.02;
static const double PENALTY_W    = 20.0;
static const int    LOCAL_DIST   = 8;
static const int    BRUTE_N      = 9;     // exact DFS up to this n

// move mix: cumulative thresholds out of 10000
static const int MIX_PRED = 1500;   // directed predecessor insert (single element)   15.00%
static const int MIX_SUCC = 4500;   // directed successor insert (single element)     30.00%
static const int MIX_INS  = 8075;   // random insert / short segment move              35.75%
static const int MIX_SWAP = 9175;   // swap                                            11.00%
static const int MIX_OR   = 9450;   // or-opt segment (len 2..6), random destination    2.75%
                                    // rest: directed segment insert (len 2..4)         5.50%

int n, M;
ll L0, B;
double Qsum = 0;
ll Ov[MAXN], pin_[MAXN], pout_[MAXN];
struct SRPair { float s, r; };
static SRPair MX[MAXN][MAXN];
int lo[MAXN], hi[MAXN];            // tightened (implied) bounds used by the search
int lo0[MAXN], hi0[MAXN];          // original bounds used only by the validator
vector<int> preds[MAXN], succs[MAXN];
vector<pair<int,int>> edgesList;   // original precedence edges
vector<int> topSucc[MAXN], topPred[MAXN];
static bool adjOk[MAXN][MAXN];

// ---------- timing ----------
static chrono::steady_clock::time_point WALL0;
static double CPU0 = 0;
static inline double wallSec() {
    return chrono::duration<double>(chrono::steady_clock::now() - WALL0).count();
}
static double cpuSeconds() {
#ifdef _WIN32
    FILETIME c, e, k, u;
    if (GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u)) {
        ULARGE_INTEGER a, b;
        a.LowPart = k.dwLowDateTime; a.HighPart = k.dwHighDateTime;
        b.LowPart = u.dwLowDateTime; b.HighPart = u.dwHighDateTime;
        return (double)(a.QuadPart + b.QuadPart) * 1e-7;
    }
    return wallSec();
#else
    timespec ts;
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts) == 0) return ts.tv_sec + ts.tv_nsec * 1e-9;
    return wallSec();
#endif
}
static inline double elapsed() {
#if USE_CPU_TIMER
    return cpuSeconds() - CPU0;
#else
    return wallSec();
#endif
}
static inline bool timeUp(double tEnd) { return elapsed() > tEnd || wallSec() > WALL_GUARD; }

// ---------- RNG ----------
uint64_t rngState = 712367;
static inline uint64_t rng64() {
    uint64_t z = (rngState += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}
static inline uint64_t rnd(uint64_t k) { return (uint64_t)(((unsigned __int128)rng64() * k) >> 64); }
static inline double urand() { return (rng64() >> 11) * (1.0 / 9007199254740992.0); }

// ---------- preprocessing ----------
void propagateIntervalsAndBuildAdj() {
    vector<int> indeg(n), topo;
    topo.reserve(n);
    for (int i = 0; i < n; i++) indeg[i] = preds[i].size();
    queue<int> q;
    for (int i = 0; i < n; i++) if (!indeg[i]) q.push(i);
    while (!q.empty()) {
        int u = q.front(); q.pop(); topo.push_back(u);
        for (int v : succs[u]) if (--indeg[v] == 0) q.push(v);
    }
    vector<bitset<MAXN>> reach(n), reachRev(n);
    for (int k = (int)topo.size() - 1; k >= 0; k--) {
        int u = topo[k];
        for (int v : succs[u]) { reach[u].set(v); reach[u] |= reach[v]; }
    }
    for (int k = 0; k < (int)topo.size(); k++) {
        int v = topo[k];
        for (int u : preds[v]) { reachRev[v].set(u); reachRev[v] |= reachRev[u]; }
    }
    for (int round = 0; round < 2; round++) {
        for (int k = 0; k < (int)topo.size(); k++)
            for (int v : succs[topo[k]]) lo[v] = max(lo[v], lo[topo[k]] + 1);
        for (int k = (int)topo.size() - 1; k >= 0; k--)
            for (int v : succs[topo[k]]) hi[topo[k]] = min(hi[topo[k]], hi[v] - 1);
        for (int v = 0; v < n; v++) {                 // all ancestors before v, all descendants after
            lo[v] = max(lo[v], (int)reachRev[v].count());
            hi[v] = min(hi[v], n - 1 - (int)reach[v].count());
        }
    }
    for (int x = 0; x < n; x++)
        for (int y = 0; y < n; y++)
            adjOk[x][y] = !(x == y || max(lo[x] + 1, lo[y]) > min(hi[x] + 1, hi[y]) ||
                            reach[y].test(x) || (reach[x] & reachRev[y]).any());
}

void buildTopSucc(bool costAware) {
    const int K = 8;
    double lam = 0.002 * (Qsum + 50.0 * max(0, n - 1)) + 1e-9;
    vector<pair<double,int>> v;
    v.reserve(n);
    auto cmp = [](const pair<double,int>& a, const pair<double,int>& b) { return a.first > b.first; };
    for (int x = 0; x < n; x++) {
        v.clear();
        for (int y = 0; y < n; y++) if (adjOk[x][y]) {
            double costTerm = costAware ? lam * (double)Ov[x] * (double)pin_[y] / (double)max(1LL, B) : 0.0;
            v.emplace_back(MX[x][y].s - lam * MX[x][y].r - costTerm, y);
        }
        int k = min(K, (int)v.size());
        if ((int)v.size() > K) nth_element(v.begin(), v.begin() + K, v.end(), cmp);
        topSucc[x].clear();
        for (int t = 0; t < k; t++) topSucc[x].push_back(v[t].second);
    }
    for (int y = 0; y < n; y++) {
        v.clear();
        for (int x = 0; x < n; x++) if (adjOk[x][y]) {
            double costTerm = costAware ? lam * (double)Ov[x] * (double)pin_[y] / (double)max(1LL, B) : 0.0;
            v.emplace_back(MX[x][y].s - lam * MX[x][y].r - costTerm, x);
        }
        int k = min(K, (int)v.size());
        if ((int)v.size() > K) nth_element(v.begin(), v.begin() + K, v.end(), cmp);
        topPred[y].clear();
        for (int t = 0; t < k; t++) topPred[y].push_back(v[t].second);
    }
}

// ---------- exact validator (uses ORIGINAL constraints) ----------
bool validOrder(const int* o) {
    vector<int> pos(n, -1);
    for (int k = 0; k < n; k++) {
        if (o[k] < 0 || o[k] >= n || pos[o[k]] != -1) return false;
        pos[o[k]] = k;
    }
    for (int i = 0; i < n; i++) if (pos[i] < lo0[i] || pos[i] > hi0[i]) return false;
    for (auto& e : edgesList) if (pos[e.first] >= pos[e.second]) return false;
    ll pref = L0, cost = 0;
    for (int k = 0; k < n; k++) {
        int x = o[k];
        cost += pin_[x] * pref + pout_[x] * Ov[x];
        pref += Ov[x];
    }
    return cost <= B;
}

// ---------- exact solver for tiny n ----------
static int bfBest[16], bfCur[16];
static bool bfUsed[16], bfFound = false;
static double bfObj = -1e300;
void bfDfs(int k, int prev, ll T, ll cost, double G, double E) {
    if (k == n) {
        double f = log(Qsum + G + 1e-9) - (double)cost / (double)B - 0.002 * E;
        if (f > bfObj) { bfObj = f; memcpy(bfBest, bfCur, sizeof(int) * n); bfFound = true; }
        return;
    }
    for (int i = 0; i < n; i++) {
        if (bfUsed[i] || k < lo[i] || k > hi[i]) continue;
        bool ok = true;
        for (int p : preds[i]) if (!bfUsed[p]) { ok = false; break; }
        if (!ok) continue;
        ll c = cost + pin_[i] * (L0 + T) + pout_[i] * Ov[i];
        if (c > B) continue;
        double g = G, e = E;
        if (prev >= 0) { g += MX[prev][i].s; e += MX[prev][i].r; }
        bfUsed[i] = true; bfCur[k] = i;
        bfDfs(k + 1, i, T + Ov[i], c, g, e);
        bfUsed[i] = false;
    }
}

// ---------- current state ----------
int ordA[MAXN], posA[MAXN];
ll prefO[MAXN + 1], prefPin[MAXN + 1];
double curG, curE;
ll curCost;

void setState(const int* o) {
    for (int k = 0; k < n; k++) { ordA[k] = o[k]; posA[o[k]] = k; }
    prefO[0] = 0; prefPin[0] = 0;
    curG = curE = 0; curCost = 0;
    for (int k = 0; k < n; k++) {
        int x = ordA[k];
        curCost += pin_[x] * (L0 + prefO[k]) + pout_[x] * Ov[x];
        prefO[k + 1] = prefO[k] + Ov[x];
        prefPin[k + 1] = prefPin[k] + pin_[x];
        if (k + 1 < n) { curG += MX[x][ordA[k + 1]].s; curE += MX[x][ordA[k + 1]].r; }
    }
}

// ---------- initial order (EDF on the propagated bounds) ----------
vector<int> initialOrder() {
    vector<int> indeg(n);
    for (int i = 0; i < n; i++) indeg[i] = preds[i].size();
    vector<char> done(n, 0);
    vector<int> ord;
    for (int k = 0; k < n; k++) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (done[i] || indeg[i] > 0 || lo[i] > k) continue;
            if (best == -1 || hi[i] < hi[best] ||
                (hi[i] == hi[best] && (double)Ov[i] * pin_[best] < (double)Ov[best] * pin_[i]))
                best = i;
        }
        if (best == -1) for (int i = 0; i < n; i++) if (!done[i] && indeg[i] == 0) { best = i; break; }
        done[best] = 1; ord.push_back(best);
        for (int v : succs[best]) indeg[v]--;
    }
    return ord;
}

// ---------- pending move ----------
// mKind == 0: move segment [mI .. mI+mLen-1] so that it starts at mDest (mDest != mI)
// mKind == 1: swap the elements at positions mI < mDest
int mKind, mI, mLen, mDest;
double dG, dE;
ll dC;

// Moving [i..i+len-1] right by d: only the segment's upper bounds, the shifted block's
// lower bounds, and segment->block precedence pairs can break.
inline bool checkShiftFwd(int i, int len, int d) {
    int bnd = i + len - 1 + d;
    for (int k = i; k < i + len; k++) if (k + d > hi[ordA[k]]) return false;
    for (int k = i + len; k <= bnd; k++) if (k - len < lo[ordA[k]]) return false;
    for (int k = i; k < i + len; k++)
        for (int s : succs[ordA[k]]) if (posA[s] >= i + len && posA[s] <= bnd) return false;
    return true;
}
inline bool checkShiftBwd(int i, int len, int d) {
    int beg = i - d;
    for (int k = i; k < i + len; k++) if (k - d < lo[ordA[k]]) return false;
    for (int k = beg; k < i; k++) if (k + len > hi[ordA[k]]) return false;
    for (int k = i; k < i + len; k++)
        for (int pr : preds[ordA[k]]) if (posA[pr] >= beg && posA[pr] < i) return false;
    return true;
}

static inline bool planMoveTo(int i, int len, int dest) {
    if (dest == i || dest < 0 || dest + len > n) return false;
    mKind = 0; mI = i; mLen = len; mDest = dest;
    return dest > i ? checkShiftFwd(i, len, dest - i) : checkShiftBwd(i, len, i - dest);
}
static inline bool planShift(int i, int len, bool fwd, int lim) {
    if (fwd) {
        int mx = min(lim, n - i - len);
        if (mx < 1) return false;
        return planMoveTo(i, len, i + 1 + (int)rnd(mx));
    }
    int mx = min(lim, i);
    if (mx < 1) return false;
    return planMoveTo(i, len, i - 1 - (int)rnd(mx));
}
// put segment [i, i+len) immediately before element y / immediately after element x
static inline bool placeBefore(int i, int len, int y) {
    int p = posA[y];
    if (p >= i && p <= i + len - 1) return false;
    return planMoveTo(i, len, p > i + len - 1 ? p - len : p);
}
static inline bool placeAfter(int i, int len, int x) {
    int p = posA[x];
    if (p >= i && p <= i + len - 1) return false;
    return planMoveTo(i, len, p < i ? p + 1 : p - len + 1);
}

bool tryMove() {
    int u = (int)rnd(10000);
    if (u < MIX_PRED) {                              // x -> immediately before y, x a top pred of y
        int y = ordA[rnd(n)];
        const auto& vec = topPred[y];
        if (vec.empty()) return false;
        int x = vec[rnd(vec.size())];
        if (!placeBefore(posA[x], 1, y)) return false;
    } else if (u < MIX_SUCC) {                       // y -> immediately after x, y a top succ of x
        int x = ordA[rnd(n)];
        const auto& vec = topSucc[x];
        if (vec.empty()) return false;
        int y = vec[rnd(vec.size())];
        if (!placeAfter(posA[y], 1, x)) return false;
    } else if (u < MIX_INS) {                        // random insert / short segment move
        int len = (rnd(13) < 9) ? 1 : 2 + (int)rnd(4);
        if (len > n - 1) len = 1;
        int i = (int)rnd(n - len + 1);
        bool fwd = rng64() & 1;
        if (fwd && i + len > n - 1) fwd = false;
        if (!fwd && i < 1) fwd = true;
        int lim = (rnd(10) < 7) ? LOCAL_DIST : n;
        if (!planShift(i, len, fwd, lim)) return false;
    } else if (u < MIX_SWAP) {                       // swap
        int i = (int)rnd(n), j;
        if (rnd(10) < 6) j = i + 1 + (int)rnd(LOCAL_DIST); else j = (int)rnd(n);
        if (j >= n || i == j) return false;
        int a = min(i, j), b = max(i, j);
        int ua = ordA[a], ub = ordA[b];
        if (b < lo[ua] || b > hi[ua] || a < lo[ub] || a > hi[ub]) return false;
        for (int s : succs[ua]) if (posA[s] <= b) return false;
        for (int pr : preds[ub]) if (posA[pr] >= a) return false;
        mKind = 1; mI = a; mDest = b;
    } else if (u < MIX_OR) {                         // or-opt segment, random destination
        if (n < 3) return false;
        int len = 2 + (int)rnd(5);                   // 2..6
        if (len > n - 1) len = 1;
        int i = (int)rnd(n - len + 1);
        bool fwd = rng64() & 1;
        if (fwd && i + len > n - 1) fwd = false;
        if (!fwd && i < 1) fwd = true;
        int lim = (rnd(10) < 7) ? LOCAL_DIST : n;
        if (!planShift(i, len, fwd, lim)) return false;
    } else {                                         // directed segment insert
        if (n < 3) return false;
        int len = 2 + (int)rnd(3);                   // 2..4
        if (len > n - 1) len = 1;
        int i = (int)rnd(n - len + 1);
        int head = ordA[i], tail = ordA[i + len - 1];
        if (rng64() & 1) {                           // head right after a top predecessor
            const auto& vec = topPred[head];
            if (vec.empty()) return false;
            if (!placeAfter(i, len, vec[rnd(vec.size())])) return false;
        } else {                                     // tail right before a top successor
            const auto& vec = topSucc[tail];
            if (vec.empty()) return false;
            if (!placeBefore(i, len, vec[rnd(vec.size())])) return false;
        }
    }

    // O(1) cost / gain / risk deltas
    if (mKind == 0) {
        int i = mI, len = mLen, dest = mDest;
        int sFirst = ordA[i], sLast = ordA[i + len - 1];
        ll sumO_seg = prefO[i + len] - prefO[i];
        ll sumP_seg = prefPin[i + len] - prefPin[i];
        double og = 0, oe = 0, ng = 0, ne = 0;
        if (dest > i) {
            int bFirstIdx = i + len, bLastIdx = dest + len - 1;
            ll sumO_blk = prefO[bLastIdx + 1] - prefO[bFirstIdx];
            ll sumP_blk = prefPin[bLastIdx + 1] - prefPin[bFirstIdx];
            dC = sumP_seg * sumO_blk - sumP_blk * sumO_seg;
            int bFirst = ordA[bFirstIdx], bLast = ordA[bLastIdx];
            if (i > 0) {
                int L = ordA[i - 1];
                og += MX[L][sFirst].s; oe += MX[L][sFirst].r;
                ng += MX[L][bFirst].s; ne += MX[L][bFirst].r;
            }
            og += MX[sLast][bFirst].s; oe += MX[sLast][bFirst].r;
            ng += MX[bLast][sFirst].s; ne += MX[bLast][sFirst].r;
            if (bLastIdx + 1 < n) {
                int Rg = ordA[bLastIdx + 1];
                og += MX[bLast][Rg].s; oe += MX[bLast][Rg].r;
                ng += MX[sLast][Rg].s; ne += MX[sLast][Rg].r;
            }
        } else {
            int bFirstIdx = dest, bLastIdx = i - 1;
            ll sumO_blk = prefO[bLastIdx + 1] - prefO[bFirstIdx];
            ll sumP_blk = prefPin[bLastIdx + 1] - prefPin[bFirstIdx];
            dC = sumP_blk * sumO_seg - sumP_seg * sumO_blk;
            int bFirst = ordA[bFirstIdx], bLast = ordA[bLastIdx];
            if (bFirstIdx > 0) {
                int L = ordA[bFirstIdx - 1];
                og += MX[L][bFirst].s; oe += MX[L][bFirst].r;
                ng += MX[L][sFirst].s; ne += MX[L][sFirst].r;
            }
            og += MX[bLast][sFirst].s; oe += MX[bLast][sFirst].r;
            ng += MX[sLast][bFirst].s; ne += MX[sLast][bFirst].r;
            if (i + len < n) {
                int Rg = ordA[i + len];
                og += MX[sLast][Rg].s; oe += MX[sLast][Rg].r;
                ng += MX[bLast][Rg].s; ne += MX[bLast][Rg].r;
            }
        }
        dG = ng - og; dE = ne - oe;
    } else {
        int a = mI, b = mDest;
        int ua = ordA[a], ub = ordA[b];
        ll sumO_mid = prefO[b] - prefO[a + 1];
        ll sumP_mid = prefPin[b] - prefPin[a + 1];
        dC = pin_[ua] * (Ov[ub] + sumO_mid) - pin_[ub] * (Ov[ua] + sumO_mid)
           + (Ov[ub] - Ov[ua]) * sumP_mid;
        double og = 0, oe = 0, ng = 0, ne = 0;
        if (a > 0) {
            int L = ordA[a - 1];
            og += MX[L][ua].s; oe += MX[L][ua].r;
            ng += MX[L][ub].s; ne += MX[L][ub].r;
        }
        if (b == a + 1) {
            og += MX[ua][ub].s; oe += MX[ua][ub].r;
            ng += MX[ub][ua].s; ne += MX[ub][ua].r;
        } else {
            int a1 = ordA[a + 1], b1 = ordA[b - 1];
            og += MX[ua][a1].s + MX[b1][ub].s; oe += MX[ua][a1].r + MX[b1][ub].r;
            ng += MX[ub][a1].s + MX[b1][ua].s; ne += MX[ub][a1].r + MX[b1][ua].r;
        }
        if (b + 1 < n) {
            int Rg = ordA[b + 1];
            og += MX[ub][Rg].s; oe += MX[ub][Rg].r;
            ng += MX[ua][Rg].s; ne += MX[ua][Rg].r;
        }
        dG = ng - og; dE = ne - oe;
    }
    return true;
}

inline void commitMove() {
    if (mKind == 0) {
        int i = mI, len = mLen, dest = mDest;
        int seg[8];
        for (int t = 0; t < len; t++) seg[t] = ordA[i + t];
        int pa, pb;
        if (dest > i) {
            memmove(&ordA[i], &ordA[i + len], sizeof(int) * (dest - i));
            for (int t = 0; t < len; t++) ordA[dest + t] = seg[t];
            pa = i; pb = dest + len - 1;
        } else {
            memmove(&ordA[dest + len], &ordA[dest], sizeof(int) * (i - dest));
            for (int t = 0; t < len; t++) ordA[dest + t] = seg[t];
            pa = dest; pb = i + len - 1;
        }
        for (int k = pa; k <= pb; k++) posA[ordA[k]] = k;
        for (int k = pa + 1; k <= pb + 1; k++) {
            prefO[k] = prefO[k - 1] + Ov[ordA[k - 1]];
            prefPin[k] = prefPin[k - 1] + pin_[ordA[k - 1]];
        }
    } else {
        int a = mI, b = mDest;
        swap(ordA[a], ordA[b]);
        posA[ordA[a]] = a;
        posA[ordA[b]] = b;
        for (int k = a + 1; k <= b + 1; k++) {
            prefO[k] = prefO[k - 1] + Ov[ordA[k - 1]];
            prefPin[k] = prefPin[k - 1] + pin_[ordA[k - 1]];
        }
    }
    curG += dG; curE += dE; curCost += dC;
}

// mode 0: minimize cost (feasibility).  mode 1: maximize log-score with budget penalty.
inline double fobj(int mode, double G, double E, ll cost) {
    if (mode == 0) return -(double)cost / (double)B;
    double f = log(Qsum + G + 1e-9) - (double)cost / (double)B - 0.002 * E;
    if (cost > B) f -= PENALTY_W * (double)(cost - B) / (double)B;
    return f;
}

double calibrate(int mode) {
    double f0 = fobj(mode, curG, curE, curCost), sum = 0; int cnt = 0;
    for (int t = 0; t < 30000 && cnt < 3000; t++) {
        if (!tryMove()) continue;
        double d = fobj(mode, curG + dG, curE + dE, curCost + dC) - f0;
        if (d != 0) { sum += fabs(d); cnt++; }
    }
    return cnt ? sum / cnt : 1e-3;
}

int bestOrd[MAXN];
double bestObj = -1e18;
bool haveBest = false;
long long gIters = 0, gAcc = 0;
double gBestTime = 0;

void anneal(int mode, double tEnd) {
    double avg = calibrate(mode);
    double Ts = avg * TEMP_START_F, Tk = avg * TEMP_KNEE_F;
    double fracK = log(TEMP_KNEE_F / TEMP_START_F) / log(TEMP_FAST_END_F / TEMP_START_F);
    double tBeg = elapsed(), temp = Ts, invT = 1.0 / Ts;
    double curF = fobj(mode, curG, curE, curCost);
    ll bestCost = curCost;
    static int bestCostOrd[MAXN];
    memcpy(bestCostOrd, ordA, sizeof(int) * n);
    if (mode == 1 && curCost <= B && curF > bestObj) {
        bestObj = curF; memcpy(bestOrd, ordA, sizeof(int) * n); haveBest = true;
    }
    long long it = 0;
    while (true) {
        if ((++it & 127) == 0) {
            if (timeUp(tEnd)) break;
            double frac = (elapsed() - tBeg) / max(1e-9, tEnd - tBeg);
            if (mode == 1 && frac > fracK)
                temp = Tk * pow(TEMP_END_F / TEMP_KNEE_F, (min(1.0, frac) - fracK) / (1.0 - fracK));
            else
                temp = Ts * pow(TEMP_FAST_END_F / TEMP_START_F, min(1.0, frac));
            invT = 1.0 / temp;
        }
        if (mode == 0 && curCost <= B) break;
        if (!tryMove()) continue;
        ll nc = curCost + dC;
        double nf = fobj(mode, curG + dG, curE + dE, nc);
        double d = nf - curF;
        if (d >= 0 || (d * invT > -25.0 && exp(d * invT) > urand())) {
            commitMove(); curF = nf;
#ifdef LOCAL_DEBUG
            gAcc++;
#endif
            if (mode == 0) {
                if (curCost < bestCost) { bestCost = curCost; memcpy(bestCostOrd, ordA, sizeof(int) * n); }
            } else if (curCost <= B && curF > bestObj) {
                bestObj = curF; memcpy(bestOrd, ordA, sizeof(int) * n); haveBest = true;
#ifdef LOCAL_DEBUG
                gBestTime = elapsed();
#endif
            }
        }
    }
    gIters += it;
    if (mode == 0 && curCost > B) setState(bestCostOrd);
}


// ---------- v31: cost-biased (Smith-greedy) starting order ----------
static double orderG(const int* o) {
    double g = 0;
    for (int k = 0; k + 1 < n; k++) g += MX[o[k]][o[k + 1]].s;
    return g;
}
static double orderE(const int* o) {
    double e = 0;
    for (int k = 0; k + 1 < n; k++) e += MX[o[k]][o[k + 1]].r;
    return e;
}
static ll orderCost(const int* o) {
    ll c = 0; ll pref = L0;
    for (int k = 0; k < n; k++) { int x = o[k]; c += pin_[x] * pref + pout_[x] * Ov[x]; pref += Ov[x]; }
    return c;
}
// Kahn topological order that always takes the available element with the smallest O/pin
// (Smith's ratio), i.e. a cost-minimising order subject to precedence and release times.
static vector<int> initialOrderSmith() {
    vector<int> indeg(n);
    for (int i = 0; i < n; i++) indeg[i] = preds[i].size();
    vector<char> done(n, 0);
    vector<int> ord;
    ord.reserve(n);
    for (int k = 0; k < n; k++) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (done[i] || indeg[i] > 0 || lo[i] > k) continue;
            if (best == -1 || (double)Ov[i] * pin_[best] < (double)Ov[best] * pin_[i]) best = i;
        }
        if (best == -1) for (int i = 0; i < n; i++) if (!done[i] && indeg[i] == 0) { best = i; break; }
        done[best] = 1; ord.push_back(best);
        for (int v : succs[best]) indeg[v]--;
    }
    return ord;
}

// ---------- main ----------
int main() {
    WALL0 = chrono::steady_clock::now();
    CPU0 = cpuSeconds();

    string buf;
    {
        const size_t CH = 1 << 20; vector<char> tmpb(CH); size_t got;
        while ((got = fread(tmpb.data(), 1, CH, stdin)) > 0) buf.append(tmpb.data(), got);
    }
    const char* p = buf.c_str();
    char* e;
    n = (int)strtol(p, &e, 10); p = e;
    L0 = strtoll(p, &e, 10); p = e;
    B = strtoll(p, &e, 10); p = e;
    for (int i = 0; i < n; i++) {
        double q = strtod(p, &e); p = e;
        Ov[i] = strtoll(p, &e, 10); p = e;
        pin_[i] = strtoll(p, &e, 10); p = e;
        pout_[i] = strtoll(p, &e, 10); p = e;
        Qsum += q;
    }
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { MX[i][j].s = (float)strtod(p, &e); p = e; }
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { MX[i][j].r = (float)strtod(p, &e); p = e; }
    M = (int)strtol(p, &e, 10); p = e;
    for (int k = 0; k < M; k++) {
        int u = (int)strtol(p, &e, 10); p = e;
        int v = (int)strtol(p, &e, 10); p = e;
        u--; v--;
        succs[u].push_back(v); preds[v].push_back(u);
        edgesList.emplace_back(u, v);
    }
    for (int i = 0; i < n; i++) {
        lo[i] = (int)strtol(p, &e, 10) - 1; p = e;
        hi[i] = (int)strtol(p, &e, 10) - 1; p = e;
        lo0[i] = lo[i]; hi0[i] = hi[i];
    }

    if (n == 1) { puts("1"); return 0; }

    propagateIntervalsAndBuildAdj();

    if (n <= BRUTE_N) {
        bfDfs(0, -1, 0, 0, 0.0, 0.0);
        if (bfFound) {
            for (int k = 0; k < n; k++) printf("%d%c", bfBest[k] + 1, k + 1 < n ? ' ' : '\n');
            return 0;
        }
    }

    vector<int> init = initialOrder();
    // v31: compare with a Smith-greedy (cost-minimising) start; keep the better of the two
    // under the true objective. The comparison is O(n) and cannot make the start worse.
    {
        vector<int> alt = initialOrderSmith();
        if (validOrder(alt.data())) {
            double fEdf = fobj(1, orderG(init.data()), orderE(init.data()), orderCost(init.data()));
            double fAlt = fobj(1, orderG(alt.data()), orderE(alt.data()), orderCost(alt.data()));
            if (fAlt > fEdf) init = alt;
        }
    }
    setState(init.data());
    buildTopSucc((double)curCost / (double)max(1LL, B) > 0.90);

    static int safeOrd[MAXN];
    bool haveSafe = false;
    if (curCost <= B && validOrder(ordA)) { memcpy(safeOrd, ordA, sizeof(int) * n); haveSafe = true; }

    if (curCost > B) anneal(0, PHASE1_CAP);
    if (curCost > B) anneal(0, PHASE1_EXT);
    if (!haveSafe && curCost <= B && validOrder(ordA)) { memcpy(safeOrd, ordA, sizeof(int) * n); haveSafe = true; }

    anneal(1, TIME_LIMIT);

    // choose the first VALID candidate
    static int curSnap[MAXN];
    memcpy(curSnap, ordA, sizeof(int) * n);
    const int* cands[4] = { haveBest ? bestOrd : nullptr, haveSafe ? safeOrd : nullptr, curSnap, init.data() };
    const int* out = nullptr;
    for (int c = 0; c < 4 && !out; c++) if (cands[c] && validOrder(cands[c])) out = cands[c];
    if (!out) out = haveBest ? bestOrd : curSnap;   // nothing valid: best effort

#ifdef LOCAL_DEBUG
    {
        double G = 0, E = 0; ll cost = 0, pref = L0;
        for (int k = 0; k < n; k++) {
            int x = out[k]; cost += pin_[x] * pref + pout_[x] * Ov[x]; pref += Ov[x];
            if (k + 1 < n) { G += MX[x][out[k + 1]].s; E += MX[x][out[k + 1]].r; }
        }
        double U = Qsum + 100.0 * (n - 1);
        fprintf(stderr, "iters=%lld acc=%lld cpu=%.3f wall=%.3f bestAt=%.3f valid=%d\n"
                        "(Q+G)/U=%.5f Cost/B=%.5f E=%.4f est_points=%.4f\n",
                gIters, gAcc, elapsed(), wallSec(), gBestTime, (int)validOrder(out),
                (Qsum + G) / U, (double)cost / B, E,
                100.0 * (Qsum + G) / U * exp(-(double)cost / B) * exp(-0.002 * E));
    }
#endif
    for (int k = 0; k < n; k++) printf("%d%c", out[k] + 1, k + 1 < n ? ' ' : '\n');
    return 0;
}
