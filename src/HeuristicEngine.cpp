#include "HeuristicEngine.h"
#include <algorithm>
#include <numeric>
#include <chrono>
#include <queue>
#include <map>
#include <set>
#include <iostream>
#include <iomanip>
#include <cmath>
using namespace std;
using namespace std::chrono;

// ── Timer helper ─────────────────────────────────────────────────────────────
static double elapsed(high_resolution_clock::time_point t0) {
    return duration<double, milli>(high_resolution_clock::now() - t0).count();
}

// ── toItems ───────────────────────────────────────────────────────────────────
vector<HeuristicEngine::Item> HeuristicEngine::toItems(
    const vector<Listing>& listings,
    const string& weightField, const string& valueField, int maxItems)
{
    int n = maxItems > 0 ? min(maxItems, (int)listings.size()) : (int)listings.size();
    vector<Item> items;
    items.reserve(n);
    for (int i = 0; i < n; ++i) {
        const auto& l = listings[i];
        double w = (weightField == "price") ? (l.price > 0 ? l.price : l.minimum_nights)
                                             : max(1, l.minimum_nights);
        double v = (valueField == "rating")  ? l.review_scores_rating
                                              : (double)l.number_of_reviews;
        if (w <= 0 || v <= 0) continue;
        items.push_back({i, w, v, l.name.substr(0, 50)});
    }
    return items;
}

// ── Greedy Knapsack O(n log n) ────────────────────────────────────────────────
HeuristicEngine::Solution HeuristicEngine::greedyKnapsack(
    vector<Item> items, double capacity)
{
    auto t0 = high_resolution_clock::now();
    sort(items.begin(), items.end(),
         [](const Item& a, const Item& b){ return a.value/a.weight > b.value/b.weight; });

    Solution sol; sol.algorithm = "Greedy-Knapsack"; sol.totalValue = sol.totalWeight = 0;
    double rem = capacity;
    for (const auto& it : items) {
        if (rem <= 0) break;
        if (it.weight <= rem) {
            sol.selected.push_back(it.id);
            sol.totalValue  += it.value;
            sol.totalWeight += it.weight;
            rem -= it.weight;
        }
    }
    sol.timeMs = elapsed(t0);
    return sol;
}

// ── Knapsack 0/1 DP O(n*W) ───────────────────────────────────────────────────
HeuristicEngine::Solution HeuristicEngine::knapsack01DP(
    const vector<Item>& items, int capacity)
{
    auto t0 = high_resolution_clock::now();
    int n = (int)items.size(), W = capacity;
    vector<int> wt(n), val(n);
    for (int i = 0; i < n; ++i) {
        wt[i]  = max(1, (int)round(items[i].weight));
        val[i] = (int)round(items[i].value * 100);
    }

    // Tabla completa para reconstrucción
    vector<vector<int>> dp(n+1, vector<int>(W+1, 0));
    for (int i = 1; i <= n; ++i)
        for (int w = 0; w <= W; ++w) {
            dp[i][w] = dp[i-1][w];
            if (wt[i-1] <= w)
                dp[i][w] = max(dp[i][w], dp[i-1][w-wt[i-1]] + val[i-1]);
        }

    Solution sol; sol.algorithm = "Knapsack-DP";
    sol.totalValue = dp[n][W] / 100.0; sol.totalWeight = 0;
    int w = W;
    for (int i = n; i > 0; --i)
        if (dp[i][w] != dp[i-1][w]) {
            sol.selected.push_back(items[i-1].id);
            sol.totalWeight += items[i-1].weight;
            w -= wt[i-1];
        }
    sol.timeMs = elapsed(t0);
    return sol;
}

// ── Backtracking ──────────────────────────────────────────────────────────────
double HeuristicEngine::upperBound(const vector<Item>& items, int idx,
                                    double remW, double curV) {
    double ub = curV, rem = remW;
    for (int i = idx; i < (int)items.size() && rem > 0; ++i) {
        if (items[i].weight <= rem) { ub += items[i].value; rem -= items[i].weight; }
        else { ub += (rem / items[i].weight) * items[i].value; rem = 0; }
    }
    return ub;
}

void HeuristicEngine::btHelper(const vector<Item>& items, int capacity,
                                int idx, double curW, double curV,
                                vector<int>& curSel, Solution& best) {
    if (curV > best.totalValue) {
        best.totalValue = curV; best.totalWeight = curW; best.selected = curSel;
    }
    if (idx >= (int)items.size()) return;
    if (upperBound(items, idx, capacity - curW, curV) <= best.totalValue) return;

    if (curW + items[idx].weight <= capacity) {
        curSel.push_back(items[idx].id);
        btHelper(items, capacity, idx+1, curW+items[idx].weight, curV+items[idx].value, curSel, best);
        curSel.pop_back();
    }
    btHelper(items, capacity, idx+1, curW, curV, curSel, best);
}

HeuristicEngine::Solution HeuristicEngine::backtrackingKnapsack(
    const vector<Item>& items, int capacity)
{
    auto t0 = high_resolution_clock::now();
    auto sorted = items;
    sort(sorted.begin(), sorted.end(),
         [](const Item& a, const Item& b){ return a.value/a.weight > b.value/b.weight; });

    Solution best; best.algorithm = "Backtracking"; best.totalValue = best.totalWeight = 0;
    vector<int> cur;
    btHelper(sorted, capacity, 0, 0, 0, cur, best);
    best.timeMs = elapsed(t0);
    return best;
}

// ── Branch & Bound ────────────────────────────────────────────────────────────
HeuristicEngine::Solution HeuristicEngine::branchAndBound(
    vector<Item> items, int capacity)
{
    auto t0 = high_resolution_clock::now();
    sort(items.begin(), items.end(),
         [](const Item& a, const Item& b){ return a.value/a.weight > b.value/b.weight; });

    struct Node { int lvl; double val, wt, bound; vector<int> sel; };
    auto cmp = [](const Node& a, const Node& b){ return a.bound < b.bound; };
    priority_queue<Node, vector<Node>, decltype(cmp)> pq(cmp);
    pq.push({-1, 0, 0, upperBound(items, 0, capacity, 0), {}});

    Solution best; best.algorithm = "Branch-Bound"; best.totalValue = best.totalWeight = 0;
    while (!pq.empty()) {
        auto cur = pq.top(); pq.pop();
        if (cur.bound <= best.totalValue) continue;
        int lvl = cur.lvl + 1;
        if (lvl >= (int)items.size()) continue;

        // Tomar
        double nw = cur.wt + items[lvl].weight, nv = cur.val + items[lvl].value;
        if (nw <= capacity) {
            Node child{lvl, nv, nw, upperBound(items, lvl+1, capacity-nw, nv), cur.sel};
            child.sel.push_back(items[lvl].id);
            if (nv > best.totalValue) { best.totalValue = nv; best.totalWeight = nw; best.selected = child.sel; }
            if (child.bound > best.totalValue) pq.push(child);
        }
        // No tomar
        Node skip{lvl, cur.val, cur.wt, upperBound(items, lvl+1, capacity-cur.wt, cur.val), cur.sel};
        if (skip.bound > best.totalValue) pq.push(skip);
    }
    best.timeMs = elapsed(t0);
    return best;
}

// ── Set Cover Greedy ──────────────────────────────────────────────────────────
vector<string> HeuristicEngine::greedySetCover(const vector<Listing>& listings) {
    map<string, set<string>> barrio_types;
    set<string> universe;
    for (const auto& l : listings) {
        if (l.neighbourhood.empty() || l.room_type.empty()) continue;
        barrio_types[l.neighbourhood].insert(l.room_type);
        universe.insert(l.room_type);
    }

    set<string> covered;
    vector<string> result;
    while (covered != universe && !barrio_types.empty()) {
        string best; int bestCnt = -1;
        for (const auto& [b, types] : barrio_types) {
            int cnt = 0;
            for (const auto& t : types) if (!covered.count(t)) ++cnt;
            if (cnt > bestCnt) { bestCnt = cnt; best = b; }
        }
        if (best.empty() || bestCnt == 0) break;
        result.push_back(best);
        for (const auto& t : barrio_types[best]) covered.insert(t);
        barrio_types.erase(best);
    }
    return result;
}

// ── Vertex Cover Greedy ───────────────────────────────────────────────────────
vector<int> HeuristicEngine::greedyVertexCover(
    int numNodes, const vector<pair<int,int>>& edges)
{
    vector<int> degree(numNodes, 0);
    set<pair<int,int>> uncovered;
    for (const auto& [u, v] : edges) {
        uncovered.insert({min(u,v), max(u,v)});
        degree[u]++; degree[v]++;
    }

    vector<bool> inCover(numNodes, false);
    vector<int> cover;
    while (!uncovered.empty()) {
        int best = -1, bestDeg = -1;
        for (int i = 0; i < numNodes; ++i)
            if (!inCover[i] && degree[i] > bestDeg) { bestDeg = degree[i]; best = i; }
        if (best == -1) break;
        inCover[best] = true; cover.push_back(best);
        vector<pair<int,int>> rem;
        for (const auto& e : uncovered)
            if (e.first == best || e.second == best) {
                rem.push_back(e); degree[e.first]--; degree[e.second]--;
            }
        for (const auto& e : rem) uncovered.erase(e);
    }
    return cover;
}

// ── Utilidades ────────────────────────────────────────────────────────────────
double HeuristicEngine::solutionQuality(const Solution& sol, double opt) {
    return opt > 0 ? sol.totalValue / opt : 0;
}

void HeuristicEngine::printSolution(const Solution& sol,
                                     const vector<Item>& items, int maxShow) {
    cout << "\n  [" << sol.algorithm << "]"
         << " valor=" << fixed << setprecision(2) << sol.totalValue
         << " peso=" << sol.totalWeight
         << " items=" << sol.selected.size()
         << " t=" << sol.timeMs << "ms\n";
    int shown = 0;
    for (int idx : sol.selected) {
        if (shown++ >= maxShow) break;
        for (const auto& it : items)
            if (it.id == idx) { cout << "    • " << it.name << " (w=" << it.weight << " v=" << it.value << ")\n"; break; }
    }
    if ((int)sol.selected.size() > maxShow)
        cout << "    ... y " << sol.selected.size() - maxShow << " mas\n";
}
