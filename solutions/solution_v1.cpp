// ICPC 2026 Online Challenge 2 - Problem A: Multi-Agent Collaboration Routing
// v1: EDF initial order -> SA on cost until feasible -> SA on score (budget as hard constraint)
#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

static const int MAXN = 500;
int n, M;
ll L0, B;
double Qv[MAXN];
ll Ov[MAXN], pin_[MAXN], pout_[MAXN];
static double S[MAXN][MAXN], R[MAXN][MAXN];
int lo[MAXN], hi[MAXN];             // 0-indexed position intervals
vector<int> preds[MAXN], succs[MAXN];
double Qsum = 0;

chrono::steady_clock::time_point T0;
double elapsed() {
    return chrono::duration<double>(chrono::steady_clock::now() - T0).count();
}

inline void evalOrder(const int* a, double& G, double& E, ll& cost) {
    G = 0; E = 0; cost = 0;
    ll pref = L0;
    for (int k = 0; k < n; k++) {
        int x = a[k];
        cost += pin_[x] * pref + pout_[x] * Ov[x];
        pref += Ov[x];
        if (k + 1 < n) { G += S[x][a[k + 1]]; E += R[x][a[k + 1]]; }
    }
}

inline double objective(double G, double E, ll cost) {
    return log(Qsum + G + 1e-9) - (double)cost / (double)B - 0.002 * E;
}

// initial order: precedence-aware earliest-deadline-first, tie-break by O/pin (cheap first)
vector<int> initialOrder() {
    vector<int> l(lo, lo + n), r(hi, hi + n);
    vector<int> indeg(n, 0), topo;
    for (int i = 0; i < n; i++) indeg[i] = preds[i].size();
    queue<int> q;
    for (int i = 0; i < n; i++) if (!indeg[i]) q.push(i);
    while (!q.empty()) {
        int u = q.front(); q.pop();
        topo.push_back(u);
        for (int v : succs[u]) {
            l[v] = max(l[v], l[u] + 1);
            if (--indeg[v] == 0) q.push(v);
        }
    }
    for (int k = (int)topo.size() - 1; k >= 0; k--) {
        int u = topo[k];
        for (int v : succs[u]) r[u] = min(r[u], r[v] - 1);
    }
    for (int i = 0; i < n; i++) indeg[i] = preds[i].size();
    vector<char> done(n, 0);
    vector<int> ord;
    for (int k = 0; k < n; k++) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (done[i] || indeg[i] > 0 || l[i] > k) continue;
            if (best == -1 || r[i] < r[best] ||
                (r[i] == r[best] &&
                 (double)Ov[i] * pin_[best] < (double)Ov[best] * pin_[i]))
                best = i;
        }
        if (best == -1) { // fallback: any available
            for (int i = 0; i < n; i++)
                if (!done[i] && indeg[i] == 0) { best = i; break; }
        }
        done[best] = 1;
        ord.push_back(best);
        for (int v : succs[best]) indeg[v]--;
    }
    return ord;
}

int ordA[MAXN], posA[MAXN], tmp[MAXN];
mt19937_64 rng(712367);

// Validate an insert move (element at i moved to j). Constraints only.
bool validInsert(int i, int j) {
    int x = ordA[i];
    auto np = [&](int y) -> int {
        int p = posA[y];
        if (y == x) return j;
        if (i < j) { if (p > i && p <= j) return p - 1; }
        else { if (p >= j && p < i) return p + 1; }
        return p;
    };
    if (j < lo[x] || j > hi[x]) return false;
    int a = min(i, j), b = max(i, j);
    for (int k = a; k <= b; k++) {
        int y = ordA[k];
        int p = np(y);
        if (p < lo[y] || p > hi[y]) return false;
    }
    for (int p : preds[x]) if (np(p) >= j) return false;
    for (int s : succs[x]) if (np(s) <= j) return false;
    return true;
}

// Validate a swap of positions i<j.
bool validSwap(int i, int j) {
    int a = ordA[i], b = ordA[j];
    auto np = [&](int y) -> int {
        if (y == a) return j;
        if (y == b) return i;
        return posA[y];
    };
    if (j < lo[a] || j > hi[a] || i < lo[b] || i > hi[b]) return false;
    for (int p : preds[a]) if (np(p) >= j) return false;
    for (int s : succs[a]) if (np(s) <= j) return false;
    for (int p : preds[b]) if (np(p) >= i) return false;
    for (int s : succs[b]) if (np(s) <= i) return false;
    return true;
}

// Generate a random valid move into tmp; returns false if none found this try.
bool genMove() {
    if (n < 2) return false;
    int i = rng() % n, j;
    if (rng() & 1) {
        int d = 1 + rng() % 10;
        j = (rng() & 1) ? i + d : i - d;
        if (j < 0 || j >= n) return false;
    } else {
        j = rng() % n;
    }
    if (i == j) return false;
    memcpy(tmp, ordA, sizeof(int) * n);
    if (rng() % 10 < 7) { // insert
        if (!validInsert(i, j)) return false;
        if (i < j) rotate(tmp + i, tmp + i + 1, tmp + j + 1);
        else rotate(tmp + j, tmp + i, tmp + i + 1);
    } else { // swap
        int a = min(i, j), b = max(i, j);
        if (!validSwap(a, b)) return false;
        swap(tmp[a], tmp[b]);
    }
    return true;
}

void commit() {
    memcpy(ordA, tmp, sizeof(int) * n);
    for (int k = 0; k < n; k++) posA[ordA[k]] = k;
}

int main() {
    T0 = chrono::steady_clock::now();
    if (scanf("%d %lld %lld", &n, &L0, &B) != 3) return 0;
    for (int i = 0; i < n; i++) {
        scanf("%lf %lld %lld %lld", &Qv[i], &Ov[i], &pin_[i], &pout_[i]);
        Qsum += Qv[i];
    }
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) scanf("%lf", &S[i][j]);
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) scanf("%lf", &R[i][j]);
    scanf("%d", &M);
    for (int e = 0; e < M; e++) {
        int u, v; scanf("%d %d", &u, &v); u--; v--;
        succs[u].push_back(v); preds[v].push_back(u);
    }
    for (int i = 0; i < n; i++) {
        scanf("%d %d", &lo[i], &hi[i]); lo[i]--; hi[i]--;
    }

    vector<int> init = initialOrder();
    for (int k = 0; k < n; k++) { ordA[k] = init[k]; posA[ordA[k]] = k; }

    double G, E; ll cost;
    evalOrder(ordA, G, E, cost);

    const double TL1 = 1.5, TL = 4.5;

    // ---- Phase 1: reach cost <= B by minimizing cost ----
    if (cost > B) {
        int bestOrd[MAXN]; ll bestCost = cost;
        memcpy(bestOrd, ordA, sizeof(int) * n);
        ll curCost = cost;
        long long it = 0;
        while (curCost > B) {
            if ((++it & 255) == 0 && elapsed() > TL1 + 1.0) break;
            if (!genMove()) continue;
            double g, e; ll c;
            evalOrder(tmp, g, e, c);
            double delta = (double)(c - curCost) / (double)B;
            double frac = min(1.0, elapsed() / (TL1 + 1.0));
            double temp = 0.02 * (1 - frac) + 1e-5;
            if (delta <= 0 || exp(-delta / temp) > (rng() % 1000000) / 1e6) {
                commit(); curCost = c;
                if (c < bestCost) { bestCost = c; memcpy(bestOrd, ordA, sizeof(int) * n); }
            }
        }
        memcpy(ordA, bestOrd, sizeof(int) * n);
        for (int k = 0; k < n; k++) posA[ordA[k]] = k;
        evalOrder(ordA, G, E, cost);
    }

    // ---- Phase 2: maximize score with budget as hard constraint ----
    int bestOrd[MAXN];
    memcpy(bestOrd, ordA, sizeof(int) * n);
    double curObj = objective(G, E, cost);
    double bestObj = (cost <= B) ? curObj : -1e18;
    const double Tstart = 3e-3, Tend = 1e-5;
    double tStart = elapsed();
    long long it = 0;
    double temp = Tstart;
    while (true) {
        if ((++it & 255) == 0) {
            double t = elapsed();
            if (t > TL) break;
            double frac = (t - tStart) / max(1e-9, TL - tStart);
            temp = Tstart * pow(Tend / Tstart, min(1.0, frac));
        }
        if (!genMove()) continue;
        double g, e; ll c;
        evalOrder(tmp, g, e, c);
        if (c > B && cost <= B) continue;                 // keep feasible
        if (c > B && c >= cost) continue;                 // infeasible start: only improve cost
        double obj = objective(g, e, c);
        double delta = obj - curObj;
        if (delta >= 0 || exp(delta / temp) > (rng() % 1000000) / 1e6) {
            commit(); curObj = obj; cost = c;
            if (c <= B && obj > bestObj) {
                bestObj = obj; memcpy(bestOrd, ordA, sizeof(int) * n);
            }
        }
    }

    if (bestObj < -1e17) memcpy(bestOrd, ordA, sizeof(int) * n);
    for (int k = 0; k < n; k++) printf("%d%c", bestOrd[k] + 1, k + 1 < n ? ' ' : '\n');
    return 0;
}



// #1: OK [4343ms, 3MB]: points 45.4458655706 score 45.4458655706
// #2: OK [4281ms, 3MB]: points 40.0654752417 score 40.0654752417
// #3: OK [4453ms, 3MB]: points 31.5247481252 score 31.5247481252
// #4: OK [4265ms, 3MB]: points 30.8806652773 score 30.8806652773
// #5: OK [4140ms, 3MB]: points 28.3738156973 score 28.3738156973
// #6: OK [4390ms, 3MB]: points 33.5069452957 score 33.5069452957
// #7: OK [3937ms, 3MB]: points 32.0829767669 score 32.0829767669
// #8: OK [4140ms, 3MB]: points 38.8400195498 score 38.8400195498
// #9: OK [4093ms, 3MB]: points 27.9686073793 score 27.9686073793
// #10: OK [3828ms, 3MB]: points 28.9183709678 score 28.9183709678
// #11: OK [4062ms, 3MB]: points 44.8442918603 score 44.8442918603
// #12: OK [4078ms, 3MB]: points 26.6699057808 score 26.6699057808
// #13: OK [4062ms, 3MB]: points 24.8694536009 score 24.8694536009
// #14: OK [3984ms, 3MB]: points 42.6781454084 score 42.6781454084
// #15: OK [4406ms, 3MB]: points 39.6901555038 score 39.6901555038
// #16: OK [3203ms, 3MB]: points 35.2321630368 score 35.2321630368
// #17: OK [4109ms, 3MB]: points 30.9471673129 score 30.9471673129
// #18: OK [4296ms, 3MB]: points 28.1589010678 score 28.1589010678
// #19: OK [4109ms, 3MB]: points 37.8566894897 score 37.8566894897
// #20: OK [4203ms, 3MB]: points 29.2808911263 score 29.2808911263
// #21: OK [4218ms, 3MB]: points 40.0224853834 score 40.0224853834
// #22: OK [4093ms, 3MB]: points 28.0370412214 score 28.0370412214
// #23: OK [4125ms, 3MB]: points 28.2021348295 score 28.2021348295
// #24: OK [3812ms, 3MB]: points 47.1813555676 score 47.1813555676
// #25: OK [4468ms, 3MB]: points 26.5515348248 score 26.5515348248
