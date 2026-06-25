#include "GraphEngine.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <queue>
#include <map>
#include <stack>
#include <iostream>
using namespace std;

// ── Constante pi ─────────────────────────────────────────────────────────────
static const double PI = 3.14159265358979323846;

// ── Haversine (km) ────────────────────────────────────────────────────────────
double GraphEngine::haversine(double lat1, double lon1,
                               double lat2, double lon2) {
    const double R = 6371.0;
    double dLat = (lat2 - lat1) * PI / 180.0;
    double dLon = (lon2 - lon1) * PI / 180.0;
    double a = std::sin(dLat / 2) * std::sin(dLat / 2)
             + std::cos(lat1 * PI / 180.0) * std::cos(lat2 * PI / 180.0)
             * std::sin(dLon / 2) * std::sin(dLon / 2);
    return R * 2.0 * std::atan2(std::sqrt(a), std::sqrt(1.0 - a));
}

// ── Union-Find ────────────────────────────────────────────────────────────────
void GraphEngine::ufInit(int n) {
    ufParent.resize(n); ufRank.resize(n, 0);
    std::iota(ufParent.begin(), ufParent.end(), 0);
}
int GraphEngine::ufFind(int x) {
    if (ufParent[x] != x) ufParent[x] = ufFind(ufParent[x]);
    return ufParent[x];
}
void GraphEngine::ufUnite(int x, int y) {
    int rx = ufFind(x), ry = ufFind(y);
    if (rx == ry) return;
    if (ufRank[rx] < ufRank[ry]) std::swap(rx, ry);
    ufParent[ry] = rx;
    if (ufRank[rx] == ufRank[ry]) ++ufRank[rx];
}

// ── Constructor ───────────────────────────────────────────────────────────────
GraphEngine::GraphEngine() : numNodes(0), tarjanTimer(0) {}

// ── addEdgeUndirected ─────────────────────────────────────────────────────────
void GraphEngine::addEdgeUndirected(int u, int v, double w) {
    adj[u].push_back({v, w});
    adj[v].push_back({u, w});
}

// ── buildProximityGraph ───────────────────────────────────────────────────────
// Construye un grafo de K vecinos mas cercanos sobre un subconjunto de listings.
// Para n <= 5000: fuerza bruta. Para n > 5000: ventana por latitud ordenada.
void GraphEngine::buildProximityGraph(const std::vector<Listing>& listings,
                                       int maxNodes, int kNeighbors) {
    int n = std::min(maxNodes, static_cast<int>(listings.size()));
    numNodes = n;
    nodes.resize(n);
    adj.assign(n, {});

    for (int i = 0; i < n; ++i) {
        nodes[i] = { listings[i].name.substr(0, 40),
                     listings[i].latitude, listings[i].longitude };
    }

    if (n <= 5000) {
        // Fuerza bruta KNN
        for (int i = 0; i < n; ++i) {
            std::vector<std::pair<double, int>> dists;
            dists.reserve(n - 1);
            for (int j = 0; j < n; ++j) {
                if (i == j) continue;
                double d = haversine(nodes[i].lat, nodes[i].lon,
                                     nodes[j].lat, nodes[j].lon);
                dists.push_back({d, j});
            }
            std::partial_sort(dists.begin(),
                              dists.begin() + std::min(kNeighbors, (int)dists.size()),
                              dists.end());
            for (int k = 0; k < std::min(kNeighbors, (int)dists.size()); ++k) {
                int j = dists[k].second;
                if (i < j) addEdgeUndirected(i, j, dists[k].first);
            }
        }
    } else {
        // Ventana por latitud: ordenar indices por lat, para cada nodo
        // revisar solo la ventana de ±latWindow grados
        const double latWindow = 0.05; // ~5.5 km
        std::vector<int> order(n);
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            return nodes[a].lat < nodes[b].lat;
        });

        for (int ii = 0; ii < n; ++ii) {
            int i = order[ii];
            std::vector<std::pair<double, int>> cands;
            // ventana hacia adelante
            for (int jj = ii + 1; jj < n; ++jj) {
                int j = order[jj];
                if (nodes[j].lat - nodes[i].lat > latWindow) break;
                double d = haversine(nodes[i].lat, nodes[i].lon,
                                     nodes[j].lat, nodes[j].lon);
                cands.push_back({d, j});
            }
            // ventana hacia atras
            for (int jj = ii - 1; jj >= 0; --jj) {
                int j = order[jj];
                if (nodes[i].lat - nodes[j].lat > latWindow) break;
                double d = haversine(nodes[i].lat, nodes[i].lon,
                                     nodes[j].lat, nodes[j].lon);
                cands.push_back({d, j});
            }
            std::partial_sort(cands.begin(),
                              cands.begin() + std::min(kNeighbors, (int)cands.size()),
                              cands.end());
            for (int k = 0; k < std::min(kNeighbors, (int)cands.size()); ++k) {
                int j = cands[k].second;
                if (i < j) addEdgeUndirected(i, j, cands[k].first);
            }
        }
    }
}

// ── buildNeighbourhoodGraph ───────────────────────────────────────────────────
// Nodos = barrios; aristas = distancia entre centroides de barrios.
void GraphEngine::buildNeighbourhoodGraph(const std::vector<Listing>& listings) {
    // Calcular centroide de cada barrio
    std::map<std::string, std::pair<double,double>> sumCoord;
    std::map<std::string, int> cnt;
    for (const auto& l : listings) {
        if (l.neighbourhood.empty()) continue;
        sumCoord[l.neighbourhood].first  += l.latitude;
        sumCoord[l.neighbourhood].second += l.longitude;
        cnt[l.neighbourhood]++;
    }

    std::vector<std::string> names;
    std::vector<double> lats, lons;
    for (auto& [nb, sum] : sumCoord) {
        names.push_back(nb);
        lats.push_back(sum.first  / cnt[nb]);
        lons.push_back(sum.second / cnt[nb]);
    }

    int n = static_cast<int>(names.size());
    numNodes = n;
    nodes.resize(n);
    adj.assign(n, {});
    for (int i = 0; i < n; ++i)
        nodes[i] = { names[i], lats[i], lons[i] };

    // Grafo completo ponderado por distancia
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j) {
            double d = haversine(lats[i], lons[i], lats[j], lons[j]);
            addEdgeUndirected(i, j, d);
        }
}

// ── Info ──────────────────────────────────────────────────────────────────────
int GraphEngine::getNumEdges() const {
    int total = 0;
    for (const auto& a : adj) total += static_cast<int>(a.size());
    return total / 2; // no dirigido
}

double GraphEngine::getMemoryMB() const {
    double bytes = 0;
    bytes += numNodes * sizeof(NodeInfo);
    for (const auto& a : adj)
        bytes += sizeof(std::vector<Edge>) + a.size() * sizeof(Edge);
    bytes += ufParent.size() * sizeof(int) * 2;
    return bytes / (1024.0 * 1024.0);
}

// ── Dijkstra ─────────────────────────────────────────────────────────────────
std::vector<double> GraphEngine::dijkstra(int src) {
    std::vector<double> dist(numNodes, INF);
    std::priority_queue<std::pair<double,int>,
                        std::vector<std::pair<double,int>>,
                        std::greater<>> pq;
    dist[src] = 0.0;
    pq.push({0.0, src});
    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (d > dist[u]) continue;
        for (const auto& e : adj[u]) {
            double nd = dist[u] + e.weight;
            if (nd < dist[e.to]) {
                dist[e.to] = nd;
                pq.push({nd, e.to});
            }
        }
    }
    return dist;
}

// ── Bellman-Ford ──────────────────────────────────────────────────────────────
std::vector<double> GraphEngine::bellmanFord(int src) {
    std::vector<double> dist(numNodes, INF);
    dist[src] = 0.0;
    // Recopilar todas las aristas
    std::vector<std::tuple<int,int,double>> edges;
    for (int u = 0; u < numNodes; ++u)
        for (const auto& e : adj[u])
            edges.emplace_back(u, e.to, e.weight);

    for (int iter = 0; iter < numNodes - 1; ++iter) {
        bool updated = false;
        for (const auto& [u, v, w] : edges) {
            if (dist[u] != INF && dist[u] + w < dist[v]) {
                dist[v] = dist[u] + w;
                updated = true;
            }
        }
        if (!updated) break; // convergencia anticipada
    }
    return dist;
}

// ── Floyd-Warshall ────────────────────────────────────────────────────────────
std::vector<std::vector<double>> GraphEngine::floydWarshall() {
    std::vector<std::vector<double>> d(numNodes, std::vector<double>(numNodes, INF));
    for (int i = 0; i < numNodes; ++i) d[i][i] = 0.0;
    for (int u = 0; u < numNodes; ++u)
        for (const auto& e : adj[u])
            d[u][e.to] = std::min(d[u][e.to], e.weight);

    for (int k = 0; k < numNodes; ++k)
        for (int i = 0; i < numNodes; ++i) {
            if (d[i][k] == INF) continue;
            for (int j = 0; j < numNodes; ++j)
                if (d[k][j] != INF)
                    d[i][j] = std::min(d[i][j], d[i][k] + d[k][j]);
        }
    return d;
}

// ── Kruskal ───────────────────────────────────────────────────────────────────
double GraphEngine::kruskal() {
    std::vector<std::tuple<double,int,int>> edges;
    for (int u = 0; u < numNodes; ++u)
        for (const auto& e : adj[u])
            if (u < e.to)
                edges.emplace_back(e.weight, u, e.to);
    std::sort(edges.begin(), edges.end());

    ufInit(numNodes);
    double total = 0.0;
    int added = 0;
    for (const auto& [w, u, v] : edges) {
        if (ufFind(u) != ufFind(v)) {
            ufUnite(u, v);
            total += w;
            if (++added == numNodes - 1) break;
        }
    }
    return total;
}

// ── Prim ──────────────────────────────────────────────────────────────────────
double GraphEngine::prim() {
    std::vector<double> key(numNodes, INF);
    std::vector<bool> inMST(numNodes, false);
    std::priority_queue<std::pair<double,int>,
                        std::vector<std::pair<double,int>>,
                        std::greater<>> pq;
    key[0] = 0.0;
    pq.push({0.0, 0});
    double total = 0.0;
    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (inMST[u]) continue;
        inMST[u] = true;
        total += d;
        for (const auto& e : adj[u]) {
            if (!inMST[e.to] && e.weight < key[e.to]) {
                key[e.to] = e.weight;
                pq.push({key[e.to], e.to});
            }
        }
    }
    return total;
}

// ── Borůvka ───────────────────────────────────────────────────────────────────
double GraphEngine::boruvka() {
    ufInit(numNodes);
    double total = 0.0;
    int components = numNodes;

    while (components > 1) {
        // cheapest[comp] = {peso, u, v} de la arista mas barata que sale del componente
        std::vector<std::tuple<double,int,int>> cheapest(
            numNodes, {INF, -1, -1});

        for (int u = 0; u < numNodes; ++u) {
            int cu = ufFind(u);
            for (const auto& e : adj[u]) {
                int cv = ufFind(e.to);
                if (cu == cv) continue;
                if (e.weight < std::get<0>(cheapest[cu]))
                    cheapest[cu] = {e.weight, u, e.to};
                if (e.weight < std::get<0>(cheapest[cv]))
                    cheapest[cv] = {e.weight, u, e.to};
            }
        }

        bool merged = false;
        for (int i = 0; i < numNodes; ++i) {
            auto [w, u, v] = cheapest[i];
            if (u == -1) continue;
            if (ufFind(u) != ufFind(v)) {
                ufUnite(u, v);
                total += w;
                --components;
                merged = true;
            }
        }
        if (!merged) break;
    }
    return total;
}

// ── DFS ───────────────────────────────────────────────────────────────────────
int GraphEngine::dfs(int src) {
    std::vector<bool> visited(numNodes, false);
    std::stack<int> stk;
    stk.push(src);
    visited[src] = true;
    int count = 0;
    while (!stk.empty()) {
        int u = stk.top(); stk.pop();
        ++count;
        for (const auto& e : adj[u]) {
            if (!visited[e.to]) {
                visited[e.to] = true;
                stk.push(e.to);
            }
        }
    }
    return count;
}

// ── Tarjan (puntos de articulacion) ──────────────────────────────────────────
void GraphEngine::tarjanDFS(int u, int par,
                             std::vector<int>& disc, std::vector<int>& low,
                             std::vector<bool>& isAP) {
    int children = 0;
    disc[u] = low[u] = ++tarjanTimer;
    for (const auto& e : adj[u]) {
        int v = e.to;
        if (!disc[v]) {
            ++children;
            tarjanDFS(v, u, disc, low, isAP);
            low[u] = std::min(low[u], low[v]);
            if (par == -1 && children > 1) isAP[u] = true;
            if (par != -1 && low[v] >= disc[u]) isAP[u] = true;
        } else if (v != par) {
            low[u] = std::min(low[u], disc[v]);
        }
    }
}

std::vector<int> GraphEngine::tarjanArticulationPoints() {
    std::vector<int> disc(numNodes, 0), low(numNodes, 0);
    std::vector<bool> isAP(numNodes, false);
    tarjanTimer = 0;
    for (int i = 0; i < numNodes; ++i)
        if (!disc[i]) tarjanDFS(i, -1, disc, low, isAP);

    std::vector<int> aps;
    for (int i = 0; i < numNodes; ++i)
        if (isAP[i]) aps.push_back(i);
    return aps;
}

// ── clear ─────────────────────────────────────────────────────────────────────
void GraphEngine::clear() {
    numNodes = 0;
    adj.clear(); nodes.clear();
    ufParent.clear(); ufRank.clear();
    tarjanTimer = 0;
}
