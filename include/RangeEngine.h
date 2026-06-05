#ifndef RANGE_ENGINE_H
#define RANGE_ENGINE_H

#include <vector>
#include <string>
#include <limits>

class RangeEngine {
public:
    enum class QueryType { SUM, MIN, MAX };

    static constexpr double INF = std::numeric_limits<double>::infinity();

    // ── Segment Tree ──────────────────────────────────────────────────────
    void   buildSegTree(const std::vector<double>& data);
    double segTreeQuery(int l, int r, QueryType type = QueryType::SUM);
    void   segTreeUpdate(int pos, double newVal);
    // Range update con lazy propagation (suma delta a todos en [l,r])
    void   segTreeRangeUpdate(int l, int r, double delta);

    // ── Fenwick Tree (BIT) ────────────────────────────────────────────────
    void   buildFenwick(const std::vector<double>& data);
    double fenwickQuery(int l, int r); // suma del rango [l,r]
    void   fenwickUpdate(int pos, double delta);

    // ── AVL Tree ──────────────────────────────────────────────────────────
    void avlInsert(double val, int id);
    // Devuelve indices de elementos con valor en [lo, hi]
    std::vector<int> avlRangeQuery(double lo, double hi);
    void avlClear();

    // ── Busqueda binaria sobre arreglo ordenado ───────────────────────────
    // Devuelve cantidad de elementos en [lo, hi]
    static int binaryRangeCount(const std::vector<double>& sorted, double lo, double hi);
    static std::pair<int,int> binaryRangeBounds(const std::vector<double>& sorted, double lo, double hi);

    // ── Memoria estimada ─────────────────────────────────────────────────
    double getSegTreeMemoryMB() const;
    double getFenwickMemoryMB() const;
    double getAVLMemoryMB()    const;

    int  getSize() const { return n; }
    void clear();
    RangeEngine();
    ~RangeEngine();

private:
    int n; // tamano del dataset

    // ── Internals Segment Tree ───────────────────────────────────────────
    std::vector<double> stSum, stMin, stMax, stLazy;
    void stBuild(const std::vector<double>& a, int node, int s, int e);
    double stQuery(int node, int s, int e, int l, int r, QueryType type);
    void stUpdate(int node, int s, int e, int pos, double val);
    void stPushDown(int node, int s, int e);
    void stRangeUpdate(int node, int s, int e, int l, int r, double delta);

    // ── Internals Fenwick ────────────────────────────────────────────────
    std::vector<double> bit;
    double bitPrefix(int i);

    // ── Internals AVL ────────────────────────────────────────────────────
    struct AVLNode {
        double val;
        int    id;
        int    height;
        int    cnt;       // nodos en subárbol (para memoria)
        AVLNode* left;
        AVLNode* right;
        AVLNode(double v, int i)
            : val(v), id(i), height(1), cnt(1), left(nullptr), right(nullptr) {}
    };
    AVLNode* avlRoot;
    int avlHeight(AVLNode* n);
    int avlBalance(AVLNode* n);
    void avlFix(AVLNode* n);
    AVLNode* avlRotR(AVLNode* y);
    AVLNode* avlRotL(AVLNode* x);
    AVLNode* avlInsertNode(AVLNode* node, double val, int id);
    void avlRangeHelper(AVLNode* node, double lo, double hi, std::vector<int>& res);
    void avlDeleteTree(AVLNode* node);
};

#endif
