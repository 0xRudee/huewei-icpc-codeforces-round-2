// ICPC 2026 Online Challenge 2 - Problem A: Multi-Agent Collaboration Routing
// v19 = keeper v18 (876.0219 [CF]) + ONE change: filter topSucc[x] and topPred[y] to
//     adjacency-feasible pairs (x, y) using DAG reachability and propagated intervals.
//     Diagnostics on v18 showed 60-82% of top-8 directed slots were permanently
//     impossible (y ancestor of x, intermediate DAG node between x and y, or disjoint
//     [lo[x]+1, hi[x]+1] vs [lo[y], hi[y]]), causing ~95% validation failure on
//     directed proposals and leaving 15-20% of agents with 0 valid directed partners.
//     Filtering to feasible adjacencies makes every topSucc/topPred entry reachable.

#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

static const int MAXN = 500;

// ---------- tunables ----------
static const double TIME_LIMIT   = 4.2;   // total seconds (limit is 5s)
static const double PHASE1_CAP   = 1.5;   // max time to reach feasibility
static const double TEMP_START_F = 0.5;   // T0 = avg|delta| * this
static const double TEMP_END_F   = 0.01;  // T1 = avg|delta| * this
static const double PENALTY_W    = 20.0;  // weight on (cost-B)/B when over budget
static const int    LOCAL_DIST   = 8;     // "local" move distance

int n, M;
ll L0, B;
double Qsum = 0;
ll Ov[MAXN], pin_[MAXN], pout_[MAXN];
static double S[MAXN][MAXN], R[MAXN][MAXN];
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
            if (x == y || max(lo[x] + 1, lo[y]) > min(hi[x] + 1, hi[y]) ||
                reach[y].test(x) || (reach[x] & reachRev[y]).any()) {
                adjOk[x][y] = false;
            } else {
                adjOk[x][y] = true;
            }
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
            v.emplace_back(S[x][y] - lam * R[x][y] - costTerm, y);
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
            v.emplace_back(S[x][y] - lam * R[x][y] - costTerm, x);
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
mt19937_64 rng(712367);
inline double urand() { return (rng() >> 11) * (1.0 / 9007199254740992.0); }

// ---------- current state ----------
int ordA[MAXN], posA[MAXN], npos[MAXN];
ll prefO[MAXN + 1];
double curG, curE;
ll curCost;

void setState(const int* o) {
    for (int k = 0; k < n; k++) { ordA[k] = o[k]; posA[o[k]] = k; npos[o[k]] = k; }
    prefO[0] = 0;
    curG = curE = 0; curCost = 0;
    for (int k = 0; k < n; k++) {
        int x = ordA[k];
        curCost += pin_[x] * (L0 + prefO[k]) + pout_[x] * Ov[x];
        prefO[k + 1] = prefO[k] + Ov[x];
        if (k + 1 < n) { curG += S[x][ordA[k + 1]]; curE += R[x][ordA[k + 1]]; }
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

// ---------- pending move (a window [pa,pb] rearranged into wbuf) ----------
int pa, pb, wbuf[MAXN];
double dG, dE;
ll dC;

// Build a random move, validate constraints, compute deltas. Leaves npos set to the
// new positions on success (call commit() or reject()).
bool tryMove() {
    int a, b, c = 0;
    int r = rng() % 100;
    int q = rng() % 100;
    if (q < 15) {                                    // directed predecessor insert
        int j = rng() % n;
        int y = ordA[j];
        const auto& vec = topPred[y];
        if (vec.empty()) return false;
        int x = vec[rng() % vec.size()];
        int p = posA[x];
        if (p == j - 1) return false;                // already immediately before y
        if (p < j) {
            a = p; b = j;
            for (int k = p + 1; k < j; k++) wbuf[c++] = ordA[k];
            wbuf[c++] = x;
            wbuf[c++] = y;
        } else {
            a = j; b = p;
            wbuf[c++] = x;
            for (int k = j; k < p; k++) wbuf[c++] = ordA[k];
        }
    } else if (q < 45) {                             // directed successor insert
        int i = rng() % n;
        if (i + 1 >= n) return false;
        int x = ordA[i];
        const auto& vec = topSucc[x];
        if (vec.empty()) return false;
        int y = vec[rng() % vec.size()];
        int p = posA[y], dest = i + 1;
        if (p == dest) return false;
        if (p < dest) {
            a = p; b = dest;
            // remove y at p, then insert it immediately after x (x starts at dest-1,
            // shifts to dest-2), keeping x's old successor z=ordA[dest] after y.
            for (int k = p + 1; k < dest; k++) wbuf[c++] = ordA[k];
            wbuf[c++] = y;
            wbuf[c++] = ordA[dest];
        } else {
            a = dest; b = p;
            wbuf[c++] = y;
            for (int k = dest; k < p; k++) wbuf[c++] = ordA[k];
        }
    } else if (r < 65) {                                   // insert / segment move
        int len = (r < 45) ? 1 : 2 + rng() % 4;
        if (len > n - 1) len = 1;
        int i = rng() % (n - len + 1);
        bool fwd = rng() & 1;
        if (fwd && i + len > n - 1) fwd = false;
        if (!fwd && i < 1) fwd = true;
        int lim = (rng() % 10 < 7) ? LOCAL_DIST : n;
        bool rev = false;  // v11: no reversals (asymmetric S/R)
        auto putSeg = [&]() {
            if (rev) for (int k = i + len - 1; k >= i; k--) wbuf[c++] = ordA[k];
            else     for (int k = i; k < i + len; k++) wbuf[c++] = ordA[k];
        };
        if (fwd) {
            int mx = min(lim, n - i - len);
            int d = 1 + rng() % mx;
            a = i; b = i + len - 1 + d;
            for (int k = i + len; k <= b; k++) wbuf[c++] = ordA[k];
            putSeg();
        } else {
            int mx = min(lim, i);
            int d = 1 + rng() % mx;
            a = i - d; b = i + len - 1;
            putSeg();
            for (int k = a; k < i; k++) wbuf[c++] = ordA[k];
        }
    } else if (r < 85) {                            // swap
        int i = rng() % n, j;
        if (rng() % 10 < 6) j = i + 1 + rng() % LOCAL_DIST; else j = rng() % n;
        if (j >= n || i == j) return false;
        a = min(i, j); b = max(i, j);
        for (int k = a; k <= b; k++) wbuf[c++] = ordA[k];
        swap(wbuf[0], wbuf[b - a]);
    } else {                                        // or-opt segment move, order preserved (v11; was: reversal)
        int len = 2 + (int)(rng() % 5);
        if (len > n - 1) len = 1;
        if (len < 1 || n < 3) return false;
        int i = (int)(rng() % (n - len + 1));
        bool fwd = rng() & 1;
        if (fwd && i + len > n - 1) fwd = false;
        if (!fwd && i < 1) fwd = true;
        int lim = (rng() % 10 < 7) ? LOCAL_DIST : n;
        if (fwd) {
            int mx = min(lim, n - i - len);
            if (mx < 1) return false;
            int d = 1 + (int)(rng() % mx);
            a = i; b = i + len - 1 + d;
            for (int k = i + len; k <= b; k++) wbuf[c++] = ordA[k];
            for (int k = i; k < i + len; k++) wbuf[c++] = ordA[k];
        } else {
            int mx = min(lim, i);
            if (mx < 1) return false;
            int d = 1 + (int)(rng() % mx);
            a = i - d; b = i + len - 1;
            for (int k = i; k < i + len; k++) wbuf[c++] = ordA[k];
            for (int k = a; k < i; k++) wbuf[c++] = ordA[k];
        }
    }
    pa = a; pb = b;
    int w = b - a + 1;

    // validate intervals + set new positions
    bool ok = true;
    for (int t = 0; t < w; t++) {
        int y = wbuf[t], p = a + t;
        npos[y] = p;
        if (p < lo[y] || p > hi[y]) ok = false;
    }
    if (ok) {
        for (int t = 0; t < w && ok; t++) {
            int y = wbuf[t];
            for (int p : preds[y]) if (npos[p] >= npos[y]) { ok = false; break; }
            if (!ok) break;
            for (int s : succs[y]) if (npos[s] <= npos[y]) { ok = false; break; }
        }
    }
    if (!ok) {
        for (int t = 0; t < w; t++) npos[wbuf[t]] = posA[wbuf[t]];
        return false;
    }

    // deltas
    ll od = 0, nw = 0, run = prefO[a];
    for (int k = a; k <= b; k++) od += pin_[ordA[k]] * prefO[k];
    for (int t = 0; t < w; t++) { int y = wbuf[t]; nw += pin_[y] * run; run += Ov[y]; }
    dC = nw - od;

    double og = 0, oe = 0, ng = 0, ne = 0;
    int k0 = max(a - 1, 0), k1 = min(b, n - 2);
    for (int k = k0; k <= k1; k++) {
        int x = ordA[k], y = ordA[k + 1];
        og += S[x][y]; oe += R[x][y];
        int x2 = (k < a) ? ordA[k] : wbuf[k - a];
        int y2 = (k + 1 > b) ? ordA[k + 1] : wbuf[k + 1 - a];
        ng += S[x2][y2]; ne += R[x2][y2];
    }
    dG = ng - og; dE = ne - oe;
    return true;
}

inline void rejectMove() {
    for (int t = 0; t <= pb - pa; t++) npos[wbuf[t]] = posA[wbuf[t]];
}
inline void commitMove() {
    for (int t = 0; t <= pb - pa; t++) { int y = wbuf[t]; ordA[pa + t] = y; posA[y] = pa + t; }
    for (int k = pa + 1; k <= pb + 1; k++) prefO[k] = prefO[k - 1] + Ov[ordA[k - 1]];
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
    double Ts = avg * TEMP_START_F, Te = avg * TEMP_END_F;
    double tBeg = elapsed(), temp = Ts;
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
            temp = Ts * pow(Te / Ts, min(1.0, frac));
        }
        if (mode == 0 && curCost <= B) break;
        if (!tryMove()) continue;
        ll nc = curCost + dC;
        double nf = fobj(mode, curG + dG, curE + dE, nc);
        double d = nf - curF;
        if (d >= 0 || exp(d / temp) > urand()) {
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
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { S[i][j] = strtod(p, &e); p = e; }
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { R[i][j] = strtod(p, &e); p = e; }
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
