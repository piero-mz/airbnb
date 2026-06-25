#include "RangeEngine.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
using namespace std;

// ═══════════════════════════════════════════════════════════════════════════════
// Constructor / Destructor
// ═══════════════════════════════════════════════════════════════════════════════
RangeEngine::RangeEngine() : n(0), avlRoot(nullptr) {}

RangeEngine::~RangeEngine() {
    avlDeleteTree(avlRoot);
    avlRoot = nullptr;
}

void RangeEngine::clear() {
    n = 0;
    stSum.clear(); stMin.clear(); stMax.clear(); stLazy.clear();
    bit.clear();
    avlDeleteTree(avlRoot);
    avlRoot = nullptr;
}

// ═══════════════════════════════════════════════════════════════════════════════
// SEGMENT TREE
// ═══════════════════════════════════════════════════════════════════════════════
void RangeEngine::buildSegTree(const std::vector<double>& data) {
    n = static_cast<int>(data.size());
    stSum.assign(4 * n, 0.0);
    stMin.assign(4 * n,  INF);
    stMax.assign(4 * n, -INF);
    stLazy.assign(4 * n, 0.0);
    stBuild(data, 1, 0, n - 1);
}

void RangeEngine::stBuild(const std::vector<double>& a, int node, int s, int e) {
    if (s == e) {
        stSum[node] = stMin[node] = stMax[node] = a[s];
        return;
    }
    int m = (s + e) / 2;
    stBuild(a, 2 * node, s, m);
    stBuild(a, 2 * node + 1, m + 1, e);
    stSum[node] = stSum[2 * node] + stSum[2 * node + 1];
    stMin[node] = std::min(stMin[2 * node], stMin[2 * node + 1]);
    stMax[node] = std::max(stMax[2 * node], stMax[2 * node + 1]);
}

void RangeEngine::stPushDown(int node, int s, int e) {
    if (stLazy[node] == 0.0) return;
    int m = (s + e) / 2;
    int lc = 2 * node, rc = 2 * node + 1;
    stSum[lc] += stLazy[node] * (m - s + 1);
    stMin[lc] += stLazy[node];
    stMax[lc] += stLazy[node];
    stLazy[lc] += stLazy[node];
    stSum[rc] += stLazy[node] * (e - m);
    stMin[rc] += stLazy[node];
    stMax[rc] += stLazy[node];
    stLazy[rc] += stLazy[node];
    stLazy[node] = 0.0;
}

double RangeEngine::segTreeQuery(int l, int r, QueryType type) {
    return stQuery(1, 0, n - 1, l, r, type);
}

double RangeEngine::stQuery(int node, int s, int e, int l, int r, QueryType type) {
    if (r < s || e < l) {
        return (type == QueryType::SUM) ? 0.0 :
               (type == QueryType::MIN) ? INF : -INF;
    }
    if (l <= s && e <= r) {
        if (type == QueryType::SUM) return stSum[node];
        if (type == QueryType::MIN) return stMin[node];
        return stMax[node];
    }
    stPushDown(node, s, e);
    int m = (s + e) / 2;
    double left  = stQuery(2 * node,     s,     m, l, r, type);
    double right = stQuery(2 * node + 1, m + 1, e, l, r, type);
    if (type == QueryType::SUM) return left + right;
    if (type == QueryType::MIN) return std::min(left, right);
    return std::max(left, right);
}

void RangeEngine::segTreeUpdate(int pos, double newVal) {
    stUpdate(1, 0, n - 1, pos, newVal);
}

void RangeEngine::stUpdate(int node, int s, int e, int pos, double val) {
    if (s == e) {
        stSum[node] = stMin[node] = stMax[node] = val;
        return;
    }
    stPushDown(node, s, e);
    int m = (s + e) / 2;
    if (pos <= m) stUpdate(2 * node,     s,     m, pos, val);
    else          stUpdate(2 * node + 1, m + 1, e, pos, val);
    stSum[node] = stSum[2 * node] + stSum[2 * node + 1];
    stMin[node] = std::min(stMin[2 * node], stMin[2 * node + 1]);
    stMax[node] = std::max(stMax[2 * node], stMax[2 * node + 1]);
}

void RangeEngine::segTreeRangeUpdate(int l, int r, double delta) {
    stRangeUpdate(1, 0, n - 1, l, r, delta);
}

void RangeEngine::stRangeUpdate(int node, int s, int e, int l, int r, double delta) {
    if (r < s || e < l) return;
    if (l <= s && e <= r) {
        stSum[node] += delta * (e - s + 1);
        stMin[node] += delta;
        stMax[node] += delta;
        stLazy[node] += delta;
        return;
    }
    stPushDown(node, s, e);
    int m = (s + e) / 2;
    stRangeUpdate(2 * node,     s,     m, l, r, delta);
    stRangeUpdate(2 * node + 1, m + 1, e, l, r, delta);
    stSum[node] = stSum[2 * node] + stSum[2 * node + 1];
    stMin[node] = std::min(stMin[2 * node], stMin[2 * node + 1]);
    stMax[node] = std::max(stMax[2 * node], stMax[2 * node + 1]);
}

double RangeEngine::getSegTreeMemoryMB() const {
    return (stSum.size() * 4 * sizeof(double)) / (1024.0 * 1024.0);
}

// ═══════════════════════════════════════════════════════════════════════════════
// FENWICK TREE (Binary Indexed Tree)
// ═══════════════════════════════════════════════════════════════════════════════
void RangeEngine::buildFenwick(const std::vector<double>& data) {
    n = static_cast<int>(data.size());
    bit.assign(n + 1, 0.0);
    for (int i = 0; i < n; ++i) {
        // Insercion en O(log n)
        int idx = i + 1;
        while (idx <= n) {
            bit[idx] += data[i];
            idx += idx & (-idx);
        }
    }
}

double RangeEngine::bitPrefix(int i) { // suma [0..i] (0-indexed)
    double s = 0.0;
    int idx = i + 1;
    while (idx > 0) { s += bit[idx]; idx -= idx & (-idx); }
    return s;
}

double RangeEngine::fenwickQuery(int l, int r) {
    if (l > r) return 0.0;
    return bitPrefix(r) - (l > 0 ? bitPrefix(l - 1) : 0.0);
}

void RangeEngine::fenwickUpdate(int pos, double delta) {
    int idx = pos + 1;
    while (idx <= n) {
        bit[idx] += delta;
        idx += idx & (-idx);
    }
}

double RangeEngine::getFenwickMemoryMB() const {
    return (bit.size() * sizeof(double)) / (1024.0 * 1024.0);
}

// ═══════════════════════════════════════════════════════════════════════════════
// AVL TREE
// ═══════════════════════════════════════════════════════════════════════════════
int RangeEngine::avlHeight(AVLNode* n) { return n ? n->height : 0; }
int RangeEngine::avlBalance(AVLNode* n) {
    return n ? avlHeight(n->left) - avlHeight(n->right) : 0;
}
void RangeEngine::avlFix(AVLNode* n) {
    if (!n) return;
    n->height = 1 + std::max(avlHeight(n->left), avlHeight(n->right));
    n->cnt = 1 + (n->left ? n->left->cnt : 0) + (n->right ? n->right->cnt : 0);
}

RangeEngine::AVLNode* RangeEngine::avlRotR(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* T = x->right;
    x->right = y;
    y->left  = T;
    avlFix(y); avlFix(x);
    return x;
}

RangeEngine::AVLNode* RangeEngine::avlRotL(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* T = y->left;
    y->left  = x;
    x->right = T;
    avlFix(x); avlFix(y);
    return y;
}

RangeEngine::AVLNode* RangeEngine::avlInsertNode(AVLNode* node, double val, int id) {
    if (!node) return new AVLNode(val, id);
    if (val <= node->val) node->left  = avlInsertNode(node->left,  val, id);
    else                  node->right = avlInsertNode(node->right, val, id);
    avlFix(node);
    int b = avlBalance(node);
    if (b > 1 && val <= node->left->val)                              return avlRotR(node);
    if (b < -1 && val > node->right->val)                            return avlRotL(node);
    if (b > 1  && val > node->left->val)  { node->left  = avlRotL(node->left);  return avlRotR(node); }
    if (b < -1 && val <= node->right->val){ node->right = avlRotR(node->right); return avlRotL(node); }
    return node;
}

void RangeEngine::avlInsert(double val, int id) {
    avlRoot = avlInsertNode(avlRoot, val, id);
}

void RangeEngine::avlRangeHelper(AVLNode* node, double lo, double hi, std::vector<int>& res) {
    if (!node) return;
    if (node->val >= lo) avlRangeHelper(node->left, lo, hi, res);
    if (node->val >= lo && node->val <= hi) res.push_back(node->id);
    if (node->val <= hi) avlRangeHelper(node->right, lo, hi, res);
}

std::vector<int> RangeEngine::avlRangeQuery(double lo, double hi) {
    std::vector<int> res;
    avlRangeHelper(avlRoot, lo, hi, res);
    return res;
}

void RangeEngine::avlClear() {
    avlDeleteTree(avlRoot);
    avlRoot = nullptr;
}

void RangeEngine::avlDeleteTree(AVLNode* node) {
    if (!node) return;
    avlDeleteTree(node->left);
    avlDeleteTree(node->right);
    delete node;
}

double RangeEngine::getAVLMemoryMB() const {
    int cnt = avlRoot ? avlRoot->cnt : 0;
    return (cnt * sizeof(AVLNode)) / (1024.0 * 1024.0);
}

// ═══════════════════════════════════════════════════════════════════════════════
// BUSQUEDA BINARIA EN ARREGLO ORDENADO
// ═══════════════════════════════════════════════════════════════════════════════
int RangeEngine::binaryRangeCount(const std::vector<double>& sorted, double lo, double hi) {
    auto it_lo = std::lower_bound(sorted.begin(), sorted.end(), lo);
    auto it_hi = std::upper_bound(sorted.begin(), sorted.end(), hi);
    return static_cast<int>(std::distance(it_lo, it_hi));
}

std::pair<int,int> RangeEngine::binaryRangeBounds(const std::vector<double>& sorted,
                                                    double lo, double hi) {
    int l = static_cast<int>(std::lower_bound(sorted.begin(), sorted.end(), lo) - sorted.begin());
    int r = static_cast<int>(std::upper_bound(sorted.begin(), sorted.end(), hi) - sorted.begin()) - 1;
    return {l, r};
}
