
Problem digest
Task

N agents (1 <= N <= 500). Choose a permutation pi (pi_k = agent at position k, 1-indexed).

Inputs per agent i: Q_i (real 0..100), O_i (int 0..50000, output length), pin_i, pout_i (int 1..10000). Matrices S (gain, 0..100, S_ii = 0) and R (risk, 0..1, R_ii = 0), both directed. M precedence edges u->v (u before v, DAG, M <= 5000). Position interval [l_i, r_i] per agent. Also L0 (1..200000) and budget B (1..1e15).

Validity (any violation => 0 points for that test)
permutation of 1..N
pos(u) < pos(v) for every precedence edge
l_i <= pos(i) <= r_i
Cost <= B, where T_k = L0 + sum_{h<k} O[pi_h]; Cost = sum_k ( pin[pi_k] * T_k + pout[pi_k] * O[pi_k] )
Score (per test, in [0, 100])
Q = sum Q_i
G = sum_{k<N} S[pi_k][pi_{k+1}]        (only consecutive pairs)
E = sum_{k<N} R[pi_k][pi_{k+1}]
U = Q + 100 (N-1)
points = 100 * (Q+G)/U * exp(-Cost/B) * exp(-0.002 * E)

Q and U are constant. The order controls G (maximize), Cost (minimize, but <= B), E (minimize). Equivalent objective for search: maximize log(Q+G) - Cost/B - 0.002*E.

Notes:

exp(-Cost/B) is in [e^-1, 1] for valid orders, so cost can swing the score by up to ~2.7x.
On the largest tests exp(-0.002 E) can be near e^-1 too: risk matters as much as gain/cost.
Final tests contain "controlled families" where each of the three terms dominates in turn.
Testset: preliminary 25 tests; final 100 tests (4 fresh siblings per preliminary test, same N and generator family).
Only the last submission with positive score counts for system testing.
Input / output format

Input tokens are whitespace-separated (do not rely on line breaks):

N L0 B
Q_i O_i pin_i pout_i          (N lines)
S matrix                      (N x N reals)
R matrix                      (N x N reals)
M
u v                           (M lines)
l_i r_i                       (N lines)

Reals look like 0, 12.5, 100.000 (1-3 digits, optional point, 1-3 decimals). Output: N integers (agent ids 1..N), whitespace separated, nothing else. At N=500 the two matrices hold 500,000 reals: use buffered input.

Useful structure
Cost = const + sum_{k<l} O[pi_k] * pin[pi_l]. Swapping adjacent a,b: a first is better iff O_a/pin_a <= O_b/pin_b (Smith's rule). Cost is minimized by sorting by O/pin ascending when constraints allow.
G and E depend only on adjacent pairs: it is a constrained asymmetric TSP-path (maximize S, minimize R) with an extra position-dependent cost term.
A window rearrangement [a,b] only changes: pairs touching the window, and the cost terms inside the window (prefix of O before position a is unchanged). This gives O(window) delta evaluation.
Feasibility: propagate intervals through the DAG (l_v = max(l_v, l_u+1), r_u = min(r_u, r_v-1)), then EDF list scheduling is a valid starting point for precedence+interval feasibility.
Budget can be tight: the statement guarantees at least one feasible order exists, but random orders are often over budget.
Official sample (sanity check)

Sample 1 output 2 1 3 4 -> approx 14.07149 points. Sample 2 output 2 3 1 -> approx 0.18363 points.

Pitfalls
Cost needs 64-bit integers (up to ~1e14 for sum pin*T). Use long long; the ratio Cost/B in double.
Do not print anything except the permutation.
0-index internally, 1-index on output.
Do not assume N is large; handle N = 1 (output 1).
