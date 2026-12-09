// ICPC 2026 Online Challenge 2 - Problem A: Multi-Agent Collaboration Routing
// v8 = v6 (v5 + window-DP reordering) + diversified restart: after the first
//     anneal+DP basin (~2.6s), restart from a randomized EDF order (random pick
//     among the 3 most urgent candidates), anneal again, and DP-polish; the
//     global best across both basins is kept.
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
// Randomized variant: at each step pick randomly among the top-3 candidates
// ranked by (deadline, O/pin), biasing toward the most urgent.
vector<int> randomizedInitialOrder() {
    vector<int> l(lo, lo + n), r(hi, hi + n);
    vector<int> indeg(n), topo;
    for (int i = 0; i < n; i++) indeg[i] = preds[i].size();
    queue<int> q;
    for (int i = 0; i < n; i++) if (!indeg[i]) q.push(i);
    while (!q.empty()) {
        int u = q.front(); q.pop();
        topo.push_back(u);
        for (int v : succs[u]) { l[v] = max(l[v], l[u] + 1); if (--indeg[v] == 0) q.push(v); }
    }
    for (int k = (int)topo.size() - 1; k >= 0; k--)
        for (int v : succs[topo[k]]) r[topo[k]] = min(r[topo[k]], r[v] - 1);
    for (int i = 0; i < n; i++) indeg[i] = preds[i].size();
    vector<char> done(n, 0);
    vector<int> ord, cand;
    for (int k = 0; k < n; k++) {
        cand.clear();
        for (int i = 0; i < n; i++)
            if (!done[i] && indeg[i] == 0 && l[i] <= k) cand.push_back(i);
        int best = -1;
        if (!cand.empty()) {
            sort(cand.begin(), cand.end(), [&](int a, int b) {
                if (r[a] != r[b]) return r[a] < r[b];
                return (double)Ov[a] * pin_[b] < (double)Ov[b] * pin_[a];
            });
            int m = min(3, (int)cand.size());
            int pick = rng() % 100, idx = 0;
            if (m == 3) idx = (pick < 60) ? 0 : (pick < 85 ? 1 : 2);
            else if (m == 2) idx = (pick < 70) ? 0 : 1;
            best = cand[idx];
        }
        if (best == -1) for (int i = 0; i < n; i++) if (!done[i] && indeg[i] == 0) { best = i; break; }
        done[best] = 1; ord.push_back(best);
        for (int v : succs[best]) indeg[v]--;
    }
    return ord;
}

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
    if (r < 65) {                                   // insert / segment move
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
    if (mode == 1 && curCost <= B && curF > bestObj) { bestObj = curF; memcpy(bestOrd, ordA, sizeof(int) * n); haveBest = true; }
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

// ---------- deterministic polish (first-improvement local search) ----------
static const int POLISH_D = 24;

// Evaluate candidate rearrangement w[0..(b-a)] for positions [a,b] using the
// same delta machinery as tryMove. On true, pa/pb/wbuf/deltas are set and npos
// updated; caller MUST commitMove() or rejectMove().
bool evalWindow(int a, int b, const int* w) {
    pa = a; pb = b;
    int wdt = b - a + 1;
    for (int t = 0; t < wdt; t++) { int y = w[t]; wbuf[t] = y; npos[y] = a + t; }
    bool ok = true;
    for (int t = 0; t < wdt && ok; t++) {
        int y = wbuf[t];
        if (a + t < lo[y] || a + t > hi[y]) ok = false;
    }
    if (ok) {
        for (int t = 0; t < wdt && ok; t++) {
            int y = wbuf[t];
            for (int p : preds[y]) if (npos[p] >= npos[y]) { ok = false; break; }
            if (!ok) break;
            for (int s : succs[y]) if (npos[s] <= npos[y]) { ok = false; break; }
        }
    }
    if (!ok) {
        for (int t = 0; t < wdt; t++) npos[wbuf[t]] = posA[wbuf[t]];
        return false;
    }
    ll od = 0, nw = 0, run = prefO[a];
    for (int k = a; k <= b; k++) od += pin_[ordA[k]] * prefO[k];
    for (int t = 0; t < wdt; t++) { int y = wbuf[t]; nw += pin_[y] * run; run += Ov[y]; }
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

void polish() {
    if (curCost > B) return;
    double curF = fobj(1, curG, curE, curCost);
    static int cand[MAXN];
    long long checks = 0;
restart_scan:
    while (true) {
        // single inserts within POLISH_D
        for (int i = 0; i < n; i++) {
            int d0 = max(0, i - POLISH_D), d1 = min(n - 1, i + POLISH_D);
            for (int dest = d0; dest <= d1; dest++) {
                if (dest == i) continue;
                if ((++checks & 255) == 0 && elapsed() > TIME_LIMIT) return;
                int a = min(i, dest), b = max(i, dest), c = 0;
                if (i < dest) { for (int k = i + 1; k <= dest; k++) cand[c++] = ordA[k]; cand[c++] = ordA[i]; }
                else { cand[c++] = ordA[i]; for (int k = dest; k < i; k++) cand[c++] = ordA[k]; }
                if (!evalWindow(a, b, cand)) continue;
                ll nc = curCost + dC;
                double nf = fobj(1, curG + dG, curE + dE, nc);
                if (nc <= B && nf > curF + 1e-12) {
                    commitMove(); curF = nf;
                    bestObj = curF; memcpy(bestOrd, ordA, sizeof(int) * n); haveBest = true;
                    goto restart_scan;
                }
                rejectMove();
            }
        }
        // swaps within POLISH_D
        for (int i = 0; i < n; i++) {
            int j1 = min(n - 1, i + POLISH_D);
            for (int j = i + 1; j <= j1; j++) {
                if ((++checks & 255) == 0 && elapsed() > TIME_LIMIT) return;
                int c = 0;
                for (int k = i; k <= j; k++) cand[c++] = ordA[k];
                swap(cand[0], cand[j - i]);
                if (!evalWindow(i, j, cand)) continue;
                ll nc = curCost + dC;
                double nf = fobj(1, curG + dG, curE + dE, nc);
                if (nc <= B && nf > curF + 1e-12) {
                    commitMove(); curF = nf;
                    bestObj = curF; memcpy(bestOrd, ordA, sizeof(int) * n); haveBest = true;
                    goto restart_scan;
                }
                rejectMove();
            }
        }
        break;  // full scan with no improving move: local optimum (within POLISH_D)
    }
}

// ---------- window DP reorder (optimal window, linearized objective) ----------
void windowPolish(double deadline = TIME_LIMIT - 0.15) {
    if (curCost > B || n < 3) return;
    const int W = 11;
    double curF = fobj(1, curG, curE, curCost);
    static int cand[MAXN];
    static double dp[1 << 12][12];
    static int parArr[1 << 12][12];
    static ll placedO[1 << 12];

    auto improveWindow = [&](int a, int b) -> bool {
        int w = b - a + 1, M = 1 << w;
        int winArr[12];
        for (int t = 0; t < w; t++) winArr[t] = ordA[a + t];
        double alpha = 1.0 / max(1.0, Qsum + curG);
        int predMask[12] = {0}, succMask[12] = {0};
        bool bad = false;
        for (int t = 0; t < w; t++) {
            int y = winArr[t];
            for (int p : preds[y]) {
                if (posA[p] >= a && posA[p] <= b) predMask[t] |= 1 << (posA[p] - a);
                else if (posA[p] > b) bad = true;
            }
            for (int s : succs[y]) {
                if (posA[s] >= a && posA[s] <= b) succMask[t] |= 1 << (posA[s] - a);
                else if (posA[s] < a) bad = true;
            }
        }
        if (bad) return false;
        placedO[0] = 0;
        for (int mask = 1; mask < M; mask++) {
            int lb = __builtin_ctz(mask);
            placedO[mask] = placedO[mask & (mask - 1)] + Ov[winArr[lb]];
        }
        const double NEG = -1e100;
        for (int mask = 0; mask < M; mask++)
            for (int l = 0; l < w; l++) { dp[mask][l] = NEG; parArr[mask][l] = -2; }
        ll basePref = L0 + prefO[a];
        for (int j = 0; j < w; j++) {
            int y = winArr[j];
            if (a < lo[y] || a > hi[y]) continue;
            if (predMask[j] != 0) continue;
            double v = -(double)(pin_[y] * basePref + pout_[y] * Ov[y]) / (double)B;
            if (a > 0) { int x = ordA[a - 1]; v += alpha * S[x][y] - 0.002 * R[x][y]; }
            dp[1 << j][j] = v;
        }
        for (int mask = 1; mask < M; mask++) {
            int pc = __builtin_popcount((unsigned)mask);
            int pos = a + pc;
            for (int last = 0; last < w; last++) {
                if (!(mask & (1 << last)) || dp[mask][last] == NEG) continue;
                int x = winArr[last];
                for (int nxt = 0; nxt < w; nxt++) {
                    if (mask & (1 << nxt)) continue;
                    if (predMask[nxt] & ~mask) continue;
                    if (succMask[nxt] & mask) continue;
                    int y = winArr[nxt];
                    if (pos < lo[y] || pos > hi[y]) continue;
                    double v = dp[mask][last] + alpha * S[x][y] - 0.002 * R[x][y]
                        - (double)(pin_[y] * (basePref + placedO[mask]) + pout_[y] * Ov[y]) / (double)B;
                    int nm = mask | (1 << nxt);
                    if (v > dp[nm][nxt]) { dp[nm][nxt] = v; parArr[nm][nxt] = last; }
                }
            }
        }
        int full = M - 1, bestLast = -1;
        double bestVal = NEG;
        for (int l = 0; l < w; l++) {
            if (dp[full][l] == NEG) continue;
            double v = dp[full][l];
            if (b + 1 < n) { int y2 = ordA[b + 1]; v += alpha * S[winArr[l]][y2] - 0.002 * R[winArr[l]][y2]; }
            if (v > bestVal) { bestVal = v; bestLast = l; }
        }
        if (bestLast < 0) return false;
        // current window's linearized value, for comparison
        double curVal = 0;
        {
            ll pref = basePref; int prevx = (a > 0 ? ordA[a - 1] : -1);
            for (int t = 0; t < w; t++) {
                int y = winArr[t];
                if (prevx != -1) curVal += alpha * S[prevx][y] - 0.002 * R[prevx][y];
                curVal -= (double)(pin_[y] * pref + pout_[y] * Ov[y]) / (double)B;
                pref += Ov[y]; prevx = y;
            }
            if (b + 1 < n) { int y2 = ordA[b + 1]; curVal += alpha * S[prevx][y2] - 0.002 * R[prevx][y2]; }
        }
        if (bestVal <= curVal + 1e-12) return false;
        int order[12];
        int mask = full, last = bestLast;
        for (int pos2 = w - 1; pos2 >= 0; pos2--) {
            order[pos2] = winArr[last];
            int pr = parArr[mask][last];
            mask &= ~(1 << last); last = pr;
        }
        for (int t = 0; t < w; t++) cand[t] = order[t];
        if (!evalWindow(a, b, cand)) return false;
        ll nc = curCost + dC;
        double nf = fobj(1, curG + dG, curE + dE, nc);
        if (nc <= B && nf > curF + 1e-12) {
            commitMove(); curF = nf;
            bestObj = curF; memcpy(bestOrd, ordA, sizeof(int) * n); haveBest = true;
            return true;
        }
        rejectMove();
        return false;
    };

    int w = min(W, n), step = max(1, w / 2);
    while (elapsed() < deadline) {
        bool improved = false;
        for (int a = 0; a + w <= n; a += step) {
            if (improveWindow(a, a + w - 1)) improved = true;
            if (elapsed() > deadline) break;
        }
        if (n >= w && (n - w) % step != 0) improveWindow(n - w, n - 1);
        if (!improved) break;
    }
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
    if (elapsed() < 2.4) anneal(1, 2.6);  // first basin
    if (haveBest) {
        setState(bestOrd);
        windowPolish(min(TIME_LIMIT - 0.15, elapsed() + 0.35));
        polish();
    }
    // diversified restart basin
    {
        vector<int> init2 = randomizedInitialOrder();
        setState(init2.data());
        if (curCost > B) anneal(0, min(TIME_LIMIT - 0.7, elapsed() + 0.5));
        if (elapsed() < TIME_LIMIT - 0.7) anneal(1, TIME_LIMIT - 0.65);
    }
    if (haveBest) {
        setState(bestOrd);
        windowPolish();
        polish();
    }

    const int* out = haveBest ? bestOrd : ordA;
    for (int k = 0; k < n; k++) printf("%d%c", out[k] + 1, k + 1 < n ? ' ' : '\n');
    return 0;
}



// #1: OK [4109ms, 4MB]: points 45.5019191574 score 45.5019191574
// #2: OK [4171ms, 4MB]: points 41.0932726778 score 41.0932726778
// #3: OK [3796ms, 7MB]: points 32.3311310949 score 32.3311310949
// #4: OK [3718ms, 4MB]: points 31.4044625223 score 31.4044625223
// #5: OK [3953ms, 7MB]: points 28.8178746906 score 28.8178746906
// #6: OK [3562ms, 7MB]: points 35.0017782652 score 35.0017782652
// #7: OK [3968ms, 3MB]: points 32.0415507392 score 32.0415507392
// #8: OK [3234ms, 4MB]: points 38.9405164535 score 38.9405164535
// #9: OK [3687ms, 4MB]: points 28.301843345 score 28.3018433450
// #10: OK [3984ms, 7MB]: points 30.8639725382 score 30.8639725382
// #11: OK [3765ms, 3MB]: points 45.2700971627 score 45.2700971627
// #12: OK [4203ms, 7MB]: points 26.8405418024 score 26.8405418024
// #13: OK [3734ms, 7MB]: points 25.0679049123 score 25.0679049123
// #14: OK [3734ms, 4MB]: points 44.1244716415 score 44.1244716415
// #15: OK [3937ms, 7MB]: points 40.7517362853 score 40.7517362853
// #16: OK [3859ms, 3MB]: points 35.2335241116 score 35.2335241116
// #17: OK [3156ms, 7MB]: points 31.074133256 score 31.0741332560
// #18: OK [3921ms, 7MB]: points 28.6132381816 score 28.6132381816
// #19: OK [3953ms, 4MB]: points 38.4558120479 score 38.4558120479
// #20: OK [3093ms, 3MB]: points 29.2808911263 score 29.2808911263
// #21: OK [3703ms, 4MB]: points 40.3711340804 score 40.3711340804
// #22: OK [3828ms, 7MB]: points 28.3786514472 score 28.3786514472
// #23: OK [4156ms, 7MB]: points 29.800499432 score 29.8004994320
// #24: OK [4125ms, 3MB]: points 47.0069710735 score 47.0069710735
// #25: OK [2578ms, 7MB]: points 26.8763416317 score 26.8763416317
