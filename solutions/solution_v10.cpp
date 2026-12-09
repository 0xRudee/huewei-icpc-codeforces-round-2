// ICPC 2026 Online Challenge 2 - Problem A: Multi-Agent Collaboration Routing
// v10 = keeper v2 (window incremental eval; insert/segment/swap/reversal moves;
//     calibrated temp; budget penalty w=20; 4.2s) + ONE change: precedence-chain
//     block moves (~15% of proposals). A chain is built by following successors
//     within a short forward span; the whole chain is removed and reinserted as a
//     contiguous block at a random spot inside a padded window (generic window
//     validation/deltas apply). Rationale: single-agent moves are often blocked by
//     preds/succs in dense DAGs, while a chain move preserves internal precedence
//     and can jump further. Base is v2 because v6/v9 [CF] showed DP variants below keeper.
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
    if ((rng() % 100) < 15) {                         // precedence-chain block move
        int chainArr[8]; int clen = 0;
        int target = 3 + (int)(rng() % 4);            // 3..6 agents
        int cur = ordA[rng() % n];
        chainArr[clen++] = cur;
        while (clen < target) {
            int last = chainArr[clen - 1];
            int candArr[64]; int ccnt = 0;
            for (int s : succs[last]) {
                if (posA[s] <= posA[last] || posA[s] > posA[last] + 10) continue;
                bool dup = false;
                for (int t = 0; t < clen; t++) if (chainArr[t] == s) { dup = true; break; }
                if (!dup && ccnt < 64) candArr[ccnt++] = s;
            }
            if (ccnt == 0) break;
            cur = candArr[rng() % ccnt];
            chainArr[clen++] = cur;
        }
        if (clen < 2) return false;
        int firstPos = posA[chainArr[0]], lastPos = posA[chainArr[clen - 1]];
        a = max(0, firstPos - (int)(rng() % (2 * LOCAL_DIST + 1)));
        b = min(n - 1, lastPos + (int)(rng() % (2 * LOCAL_DIST + 1)));
        int remArr[MAXN]; int rc = 0;
        for (int k = a; k <= b; k++) {
            int y = ordA[k]; bool inch = false;
            for (int t = 0; t < clen; t++) if (chainArr[t] == y) { inch = true; break; }
            if (!inch) remArr[rc++] = y;
        }
        int ins = (int)(rng() % (rc + 1));
        for (int t = 0; t <= rc; t++) {
            if (t == ins) for (int q = 0; q < clen; q++) wbuf[c++] = chainArr[q];
            if (t < rc) wbuf[c++] = remArr[t];
        }
        bool same = true;
        for (int t = 0; t <= b - a; t++) if (wbuf[t] != ordA[a + t]) { same = false; break; }
        if (same) return false;
    } else if (r < 65) {                                   // insert / segment move
        int len = (r < 45) ? 1 : 2 + rng() % 4;
        if (len > n - 1) len = 1;
        int i = rng() % (n - len + 1);
        bool fwd = rng() & 1;
        if (fwd && i + len > n - 1) fwd = false;
        if (!fwd && i < 1) fwd = true;
        int lim = (rng() % 10 < 7) ? LOCAL_DIST : n;
        bool rev = len > 1 && rng() % 5 == 0;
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
    } else {                                        // reverse a short segment
        int len = 2 + rng() % 7;
        if (len > n) len = n;
        if (len < 2) return false;
        a = rng() % (n - len + 1); b = a + len - 1;
        for (int k = b; k >= a; k--) wbuf[c++] = ordA[k];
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

    vector<int> init = initialOrder();
    setState(init.data());

    if (curCost > B) anneal(0, PHASE1_CAP);
    anneal(1, TIME_LIMIT);

    const int* out = haveBest ? bestOrd : ordA;
    for (int k = 0; k < n; k++) printf("%d%c", out[k] + 1, k + 1 < n ? ' ' : '\n');
    return 0;
}
