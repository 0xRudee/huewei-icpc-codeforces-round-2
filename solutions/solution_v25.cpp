// ICPC 2026 Online Challenge 2 - Problem A: Multi-Agent Collaboration Routing
// v25 = keeper v23 (886.5801 [CF]) + ONE move-mix change: a directed segment insert.
//     A 2..4 element segment is moved so that its tail sits immediately before a top
//     successor of the tail, or its head immediately after a top predecessor of the head
//     (top lists already feasibility-filtered by adjOk). Internal segment edges are
//     preserved; only the two boundary edges are targeted. This takes 10% of proposals
//     from the random-destination or-opt branch (15% -> 5%); the other four branches
//     (15/30/20/20) are untouched. Rationale: v18/v19 showed directed single-element
//     moves are the strongest branch; the random or-opt branch chooses destinations
//     uniformly and is the natural donor. Fixed seed, same schedule/deltas/commit.

#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

static const int MAXN = 500;

// ---------- tunables ----------
static const double TIME_LIMIT   = 4.2;   // total seconds (limit is 5s)
static const double PHASE1_CAP   = 1.5;   // max time to reach feasibility
static const double TEMP_START_F    = 0.5;   // T0 = avg|delta| * this
static const double TEMP_FAST_END_F = 0.01;  // v21 endpoint: fast cool, and mode-0 endpoint
static const double TEMP_KNEE_F     = 0.05;  // v23 mode-1 knee: switch to the slow tail here
static const double TEMP_END_F      = 0.02;  // v23 mode-1 tail endpoint
static const double PENALTY_W    = 20.0;  // weight on (cost-B)/B when over budget
static const int    LOCAL_DIST   = 8;     // "local" move distance

int n, M;
ll L0, B;
double Qsum = 0;
ll Ov[MAXN], pin_[MAXN], pout_[MAXN];
struct SRPair { float s, r; };
static SRPair MX[MAXN][MAXN];  // interleaved S/R, float (throughput)
int lo[MAXN], hi[MAXN];
vector<int> preds[MAXN], succs[MAXN];
vector<int> topSucc[MAXN];  // top-K feasible successors by S - lambda*R (directed moves)
vector<int> topPred[MAXN];  // top-K feasible predecessors by the same pair score (inbound)
static bool adjOk[MAXN][MAXN];

void propagateIntervalsAndBuildAdj() {
    vector<int> indeg(n), topo;
    topo.reserve(n);
    for (int i = 0; i < n; i++) indeg[i] = preds[i].size();
    queue<int> q;
    for (int i = 0; i < n; i++) if (!indeg[i]) q.push(i);
    while (!q.empty()) {
        int u = q.front(); q.pop(); topo.push_back(u);
        for (int v : succs[u]) {
            lo[v] = max(lo[v], lo[u] + 1);
            if (--indeg[v] == 0) q.push(v);
        }
    }
    for (int k = (int)topo.size() - 1; k >= 0; k--)
        for (int v : succs[topo[k]]) hi[topo[k]] = min(hi[topo[k]], hi[v] - 1);

    vector<bitset<MAXN>> reach(n), reachRev(n);
    for (int k = (int)topo.size() - 1; k >= 0; k--) {
        int u = topo[k];
        for (int v : succs[u]) { reach[u].set(v); reach[u] |= reach[v]; }
    }
    for (int k = 0; k < (int)topo.size(); k++) {
        int v = topo[k];
        for (int u : preds[v]) { reachRev[v].set(u); reachRev[v] |= reachRev[u]; }
    }
    for (int x = 0; x < n; x++) {
        for (int y = 0; y < n; y++) {
            adjOk[x][y] = !(x == y || max(lo[x] + 1, lo[y]) > min(hi[x] + 1, hi[y]) ||
                            reach[y].test(x) || (reach[x] & reachRev[y]).any());
        }
    }
}

// lambda ~ d(objective)/dE scale: 0.002*(Q+G) with G estimated at 50/edge,
// so S - lambda*R approximates a pair's objective contribution up to cost.
void buildTopSucc(bool costAware) {
    const int K = 8;
    double lam = 0.002 * (Qsum + 50.0 * max(0, n - 1)) + 1e-9;
    vector<pair<double,int>> v;
    v.reserve(n);
    for (int x = 0; x < n; x++) {
        v.clear();
        for (int y = 0; y < n; y++) if (adjOk[x][y]) {
            double costTerm = costAware
                ? lam * (double)Ov[x] * (double)pin_[y] / (double)max(1LL, B) : 0.0;
            v.emplace_back(MX[x][y].s - lam * MX[x][y].r - costTerm, y);
        }
        int k = min(K, (int)v.size());
        if ((int)v.size() > K)
            nth_element(v.begin(), v.begin() + K, v.end(),
                        [](auto& a, auto& b){ return a.first > b.first; });
        topSucc[x].clear();
        for (int t = 0; t < k; t++) topSucc[x].push_back(v[t].second);
    }
    for (int y = 0; y < n; y++) {
        v.clear();
        for (int x = 0; x < n; x++) if (adjOk[x][y]) {
            double costTerm = costAware
                ? lam * (double)Ov[x] * (double)pin_[y] / (double)max(1LL, B) : 0.0;
            v.emplace_back(MX[x][y].s - lam * MX[x][y].r - costTerm, x);
        }
        int k = min(K, (int)v.size());
        if ((int)v.size() > K)
            nth_element(v.begin(), v.begin() + K, v.end(),
                        [](auto& a, auto& b){ return a.first > b.first; });
        topPred[y].clear();
        for (int t = 0; t < k; t++) topPred[y].push_back(v[t].second);
    }
}

chrono::steady_clock::time_point T0;
double elapsed() { return chrono::duration<double>(chrono::steady_clock::now() - T0).count(); }
// splitmix64: fixed seed, ~3x cheaper than mt19937_64 per draw.
uint64_t rngState = 712367;
static inline uint64_t rng64() {
    uint64_t z = (rngState += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}
// Lemire's multiply-shift bounded draw: no integer division in the hot loop.
static inline uint64_t rnd(uint64_t k) {
    return (uint64_t)(((unsigned __int128)rng64() * k) >> 64);
}
inline double urand() { return (rng64() >> 11) * (1.0 / 9007199254740992.0); }

// ---------- current state ----------
int ordA[MAXN], posA[MAXN];
ll prefO[MAXN + 1], prefPin[MAXN + 1];
double curG, curE;
ll curCost;

void setState(const int* o) {
    for (int k = 0; k < n; k++) { ordA[k] = o[k]; posA[o[k]] = k; }
    prefO[0] = 0;
    prefPin[0] = 0;
    curG = curE = 0; curCost = 0;
    for (int k = 0; k < n; k++) {
        int x = ordA[k];
        curCost += pin_[x] * (L0 + prefO[k]) + pout_[x] * Ov[x];
        prefO[k + 1] = prefO[k] + Ov[x];
        prefPin[k + 1] = prefPin[k] + pin_[x];
        if (k + 1 < n) { curG += MX[x][ordA[k + 1]].s; curE += MX[x][ordA[k + 1]].r; }
    }
}

// ---------- initial order (precedence-aware EDF) ----------
vector<int> initialOrder() {
    vector<int> l(lo, lo + n), r(hi, hi + n);
    vector<int> indeg(n), topo;
    for (int i = 0; i < n; i++) indeg[i] = preds[i].size();
    queue<int> q;
    for (int i = 0; i < n; i++) if (!indeg[i]) q.push(i);
    while (!q.empty()) {
        int u = q.front(); q.pop(); topo.push_back(u);
        for (int v : succs[u]) { l[v] = max(l[v], l[u] + 1); if (--indeg[v] == 0) q.push(v); }
    }
    for (int k = (int)topo.size() - 1; k >= 0; k--)
        for (int v : succs[topo[k]]) r[topo[k]] = min(r[topo[k]], r[v] - 1);
    for (int i = 0; i < n; i++) indeg[i] = preds[i].size();
    vector<char> done(n, 0);
    vector<int> ord;
    for (int k = 0; k < n; k++) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (done[i] || indeg[i] > 0 || l[i] > k) continue;
            if (best == -1 || r[i] < r[best] ||
                (r[i] == r[best] && (double)Ov[i] * pin_[best] < (double)Ov[best] * pin_[i]))
                best = i;
        }
        if (best == -1) for (int i = 0; i < n; i++) if (!done[i] && indeg[i] == 0) { best = i; break; }
        done[best] = 1; ord.push_back(best);
        for (int v : succs[best]) indeg[v]--;
    }
    return ord;
}

// ---------- pending move ----------
// mKind == 0: move segment [mI .. mI+mLen-1] to start at mDest (mDest != mI)
// mKind == 1: swap elements at positions mI and mDest (mI < mDest)
int mKind, mI, mLen, mDest;
double dG, dE;
ll dC;

// Moving [i..i+len-1] right by d only tightens upper bounds on the segment, lower bounds
// on the shifted block [i+len..i+len-1+d], and flips only seg->block precedence pairs.
inline bool checkShiftFwd(int i, int len, int d) {
    int bnd = i + len - 1 + d;
    for (int k = i; k < i + len; k++) if (k + d > hi[ordA[k]]) return false;
    for (int k = i + len; k <= bnd; k++) if (k - len < lo[ordA[k]]) return false;
    for (int k = i; k < i + len; k++)
        for (int s : succs[ordA[k]]) if (posA[s] >= i + len && posA[s] <= bnd) return false;
    return true;
}

// Symmetric check for moving [i..i+len-1] left by d past [i-d..i-1].
inline bool checkShiftBwd(int i, int len, int d) {
    int beg = i - d;
    for (int k = i; k < i + len; k++) if (k - d < lo[ordA[k]]) return false;
    for (int k = beg; k < i; k++) if (k + len > hi[ordA[k]]) return false;
    for (int k = i; k < i + len; k++)
        for (int pr : preds[ordA[k]]) if (posA[pr] >= beg && posA[pr] < i) return false;
    return true;
}

// Build a random move, validate constraints with early exit, and compute O(1) deltas.
bool tryMove() {
    int r = rnd(100);
    int q = rnd(100);
    if (q < 15) {                                    // directed predecessor insert
        int j = rnd(n);
        int y = ordA[j];
        const auto& vec = topPred[y];
        if (vec.empty()) return false;
        int x = vec[rnd(vec.size())];
        int p = posA[x];
        if (p == j - 1) return false;                // already immediately before y
        mKind = 0; mI = p; mLen = 1;
        if (p < j) {
            mDest = j - 1;
            if (!checkShiftFwd(p, 1, mDest - p)) return false;
        } else {
            mDest = j;
            if (!checkShiftBwd(p, 1, p - mDest)) return false;
        }
    } else if (q < 45) {                             // directed successor insert
        int i = rnd(n);
        if (i + 1 >= n) return false;
        int x = ordA[i];
        const auto& vec = topSucc[x];
        if (vec.empty()) return false;
        int y = vec[rnd(vec.size())];
        int p = posA[y], dest = i + 1;
        if (p == dest) return false;
        mKind = 0; mI = p; mLen = 1;
        if (p < dest) {
            mDest = dest - 1;
            if (!checkShiftFwd(p, 1, mDest - p)) return false;
        } else {
            mDest = dest;
            if (!checkShiftBwd(p, 1, p - mDest)) return false;
        }
    } else if (r < 65) {                             // insert / segment move
        int len = (r < 45) ? 1 : 2 + rnd(4);
        if (len > n - 1) len = 1;
        int i = rnd(n - len + 1);
        bool fwd = rng64() & 1;
        if (fwd && i + len > n - 1) fwd = false;
        if (!fwd && i < 1) fwd = true;
        int lim = (rnd(10) < 7) ? LOCAL_DIST : n;
        mKind = 0; mI = i; mLen = len;
        if (fwd) {
            int mx = min(lim, n - i - len);
            int d = 1 + rnd(mx);
            if (!checkShiftFwd(i, len, d)) return false;
            mDest = i + d;
        } else {
            int mx = min(lim, i);
            int d = 1 + rnd(mx);
            if (!checkShiftBwd(i, len, d)) return false;
            mDest = i - d;
        }
    } else if (r < 85) {                             // swap
        int i = rnd(n), j;
        if (rnd(10) < 6) j = i + 1 + rnd(LOCAL_DIST); else j = rnd(n);
        if (j >= n || i == j) return false;
        int a = min(i, j), b = max(i, j);
        int ua = ordA[a], ub = ordA[b];
        if (b < lo[ua] || b > hi[ua] || a < lo[ub] || a > hi[ub]) return false;
        for (int s : succs[ua]) if (posA[s] <= b) return false;
        for (int pr : preds[ub]) if (posA[pr] >= a) return false;
        mKind = 1; mI = a; mDest = b;
    } else if (r < 90) {                             // or-opt segment move, order preserved
        int len = 2 + (int)(rnd(5));
        if (len > n - 1) len = 1;
        if (len < 1 || n < 3) return false;
        int i = (int)(rnd(n - len + 1));
        bool fwd = rng64() & 1;
        if (fwd && i + len > n - 1) fwd = false;
        if (!fwd && i < 1) fwd = true;
        int lim = (rnd(10) < 7) ? LOCAL_DIST : n;
        mKind = 0; mI = i; mLen = len;
        if (fwd) {
            int mx = min(lim, n - i - len);
            if (mx < 1) return false;
            int d = 1 + (int)(rnd(mx));
            if (!checkShiftFwd(i, len, d)) return false;
            mDest = i + d;
        } else {
            int mx = min(lim, i);
            if (mx < 1) return false;
            int d = 1 + (int)(rnd(mx));
            if (!checkShiftBwd(i, len, d)) return false;
            mDest = i - d;
        }
    } else {                                         // directed segment insert (v25)
        if (n < 3) return false;
        int len = 2 + (int)(rnd(3));                 // 2..4
        if (len > n - 1) len = 1;
        int i = (int)(rnd(n - len + 1));
        int head = ordA[i], tail = ordA[i + len - 1];
        int dest;
        if (rng64() & 1) {                           // head right after a top predecessor
            const auto& vec = topPred[head];
            if (vec.empty()) return false;
            int x = vec[rnd(vec.size())];
            int p = posA[x];
            if (p >= i && p <= i + len - 1) return false;
            dest = (p < i) ? p + 1 : p - len + 1;
        } else {                                     // tail right before a top successor
            const auto& vec = topSucc[tail];
            if (vec.empty()) return false;
            int y = vec[rnd(vec.size())];
            int p = posA[y];
            if (p >= i && p <= i + len - 1) return false;
            dest = (p > i + len - 1) ? p - len : p;
        }
        if (dest == i) return false;
        mKind = 0; mI = i; mLen = len; mDest = dest;
        if (dest > i) { if (!checkShiftFwd(i, len, dest - i)) return false; }
        else { if (!checkShiftBwd(i, len, i - dest)) return false; }
    }

    // O(1) cost, gain, and risk deltas
    if (mKind == 0) {
        int i = mI, len = mLen, dest = mDest;
        int sFirst = ordA[i], sLast = ordA[i + len - 1];
        ll sumO_seg = prefO[i + len] - prefO[i];
        ll sumP_seg = prefPin[i + len] - prefPin[i];
        if (dest > i) {
            int bFirstIdx = i + len, bLastIdx = dest + len - 1;
            ll sumO_blk = prefO[bLastIdx + 1] - prefO[bFirstIdx];
            ll sumP_blk = prefPin[bLastIdx + 1] - prefPin[bFirstIdx];
            dC = sumP_seg * sumO_blk - sumP_blk * sumO_seg;

            double og = 0, oe = 0, ng = 0, ne = 0;
            int bFirst = ordA[bFirstIdx], bLast = ordA[bLastIdx];
            if (i > 0) {
                int L = ordA[i - 1];
                og += MX[L][sFirst].s; oe += MX[L][sFirst].r;
                ng += MX[L][bFirst].s; ne += MX[L][bFirst].r;
            }
            og += MX[sLast][bFirst].s; oe += MX[sLast][bFirst].r;
            ng += MX[bLast][sFirst].s; ne += MX[bLast][sFirst].r;
            if (bLastIdx + 1 < n) {
                int Rgt = ordA[bLastIdx + 1];
                og += MX[bLast][Rgt].s; oe += MX[bLast][Rgt].r;
                ng += MX[sLast][Rgt].s; ne += MX[sLast][Rgt].r;
            }
            dG = ng - og; dE = ne - oe;
        } else {
            int bFirstIdx = dest, bLastIdx = i - 1;
            ll sumO_blk = prefO[bLastIdx + 1] - prefO[bFirstIdx];
            ll sumP_blk = prefPin[bLastIdx + 1] - prefPin[bFirstIdx];
            dC = sumP_blk * sumO_seg - sumP_seg * sumO_blk;

            double og = 0, oe = 0, ng = 0, ne = 0;
            int bFirst = ordA[bFirstIdx], bLast = ordA[bLastIdx];
            if (bFirstIdx > 0) {
                int L = ordA[bFirstIdx - 1];
                og += MX[L][bFirst].s; oe += MX[L][bFirst].r;
                ng += MX[L][sFirst].s; ne += MX[L][sFirst].r;
            }
            og += MX[bLast][sFirst].s; oe += MX[bLast][sFirst].r;
            ng += MX[sLast][bFirst].s; ne += MX[sLast][bFirst].r;
            if (i + len < n) {
                int Rgt = ordA[i + len];
                og += MX[sLast][Rgt].s; oe += MX[sLast][Rgt].r;
                ng += MX[bLast][Rgt].s; ne += MX[bLast][Rgt].r;
            }
            dG = ng - og; dE = ne - oe;
        }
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
            int Rgt = ordA[b + 1];
            og += MX[ub][Rgt].s; oe += MX[ub][Rgt].r;
            ng += MX[ua][Rgt].s; ne += MX[ua][Rgt].r;
        }
        dG = ng - og; dE = ne - oe;
    }
    return true;
}

inline void rejectMove() {}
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
        rejectMove();
        if (d != 0) { sum += fabs(d); cnt++; }
    }
    return cnt ? sum / cnt : 1e-3;
}

int bestOrd[MAXN];
double bestObj = -1e18;
bool haveBest = false;

void anneal(int mode, double tEnd) {
    double avg = calibrate(mode);
    double Ts = avg * TEMP_START_F, Tk = avg * TEMP_KNEE_F;
    double fracK = log(TEMP_KNEE_F / TEMP_START_F) / log(TEMP_FAST_END_F / TEMP_START_F);
    double tBeg = elapsed(), temp = Ts, invT = 1.0 / Ts;
    double curF = fobj(mode, curG, curE, curCost);
    ll bestCost = curCost;
    int bestCostOrd[MAXN];
    memcpy(bestCostOrd, ordA, sizeof(int) * n);
    if (mode == 1 && curCost <= B) { bestObj = curF; memcpy(bestOrd, ordA, sizeof(int) * n); haveBest = true; }
    long long it = 0;
    while (true) {
        if ((++it & 127) == 0) {
            double t = elapsed();
            if (t > tEnd) break;
            double frac = (t - tBeg) / max(1e-9, tEnd - tBeg);
            if (mode == 1 && frac > fracK)
                temp = Tk * pow(TEMP_END_F / TEMP_KNEE_F,
                                (min(1.0, frac) - fracK) / (1.0 - fracK));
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
            if (mode == 0) {
                if (curCost < bestCost) { bestCost = curCost; memcpy(bestCostOrd, ordA, sizeof(int) * n); }
            } else if (curCost <= B && curF > bestObj) {
                bestObj = curF; memcpy(bestOrd, ordA, sizeof(int) * n); haveBest = true;
            }
        } else rejectMove();
    }
    if (mode == 0 && curCost > B) setState(bestCostOrd);
}

// ---------- fast input ----------
int main() {
    T0 = chrono::steady_clock::now();
    // read all stdin
    string buf;
    {
        const size_t CH = 1 << 20; vector<char> tmpb(CH); size_t got;
        while ((got = fread(tmpb.data(), 1, CH, stdin)) > 0) buf.append(tmpb.data(), got);
    }
    const char* p = buf.c_str();
    char* e;
    n = strtol(p, &e, 10); p = e;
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
    M = strtol(p, &e, 10); p = e;
    for (int k = 0; k < M; k++) {
        int u = strtol(p, &e, 10); p = e;
        int v = strtol(p, &e, 10); p = e;
        u--; v--; succs[u].push_back(v); preds[v].push_back(u);
    }
    for (int i = 0; i < n; i++) {
        lo[i] = strtol(p, &e, 10) - 1; p = e;
        hi[i] = strtol(p, &e, 10) - 1; p = e;
    }

    if (n == 1) { puts("1"); return 0; }

    propagateIntervalsAndBuildAdj();
    vector<int> init = initialOrder();
    setState(init.data());
    buildTopSucc((double)curCost / (double)max(1LL, B) > 0.90);

    if (curCost > B) anneal(0, PHASE1_CAP);
    anneal(1, TIME_LIMIT);

    const int* out = haveBest ? bestOrd : ordA;
    for (int k = 0; k < n; k++) printf("%d%c", out[k] + 1, k + 1 < n ? ' ' : '\n');
    return 0;
}
