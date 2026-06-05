#ifndef GRAPH_ENGINE_H
#define GRAPH_ENGINE_H

#include <vector>
#include <string>
#include <tuple>
#include <limits>
#include "Listing.h"

class GraphEngine {
public:
    struct Edge {
        int    to;
        double weight; // distancia en km
    };

    struct NodeInfo {
        std::string label;
        double lat, lon;
    };

    static constexpr double INF = std::numeric_limits<double>::infinity();

private:
    int numNodes;
    std::vector<std::vector<Edge>> adj;
    std::vector<NodeInfo> nodes;

    // Union-Find (para Kruskal y Borůvka)
    std::vector<int> ufParent, ufRank;
    int  ufFind(int x);
    void ufUnite(int x, int y);
    void ufInit(int n);

    // Tarjan
    int tarjanTimer;
    void tarjanDFS(int u, int par,
                   std::vector<int>& disc, std::vector<int>& low,
                   std::vector<bool>& isAP);

    // Haversine entre dos coordenadas (resultado en km)
    static double haversine(double lat1, double lon1,
                            double lat2, double lon2);

    // Construccion interna
    void addEdgeUndirected(int u, int v, double w);

public:
    GraphEngine();

    // ── Construccion de grafos ───────────────────────────────────────────
    // Grafo de proximidad entre listings (KNN geografico)
    void buildProximityGraph(const std::vector<Listing>& listings,
                             int maxNodes, int kNeighbors = 5);

    // Grafo de barrios: nodos = barrios, aristas = distancia entre centroides
    void buildNeighbourhoodGraph(const std::vector<Listing>& listings);

    // ── Info ─────────────────────────────────────────────────────────────
    int    getNumNodes() const { return numNodes; }
    int    getNumEdges() const;
    double getMemoryMB() const;
    const  std::vector<NodeInfo>& getNodes() const { return nodes; }

    // ── M4a: Caminos minimos ─────────────────────────────────────────────
    std::vector<double> dijkstra(int src);
    std::vector<double> bellmanFord(int src);
    // Floyd-Warshall: solo para grafos pequenos (<=500 nodos)
    std::vector<std::vector<double>> floydWarshall();

    // ── M4b: MST ─────────────────────────────────────────────────────────
    double kruskal();
    double prim();
    double boruvka();

    // ── M4c: Recorridos y analisis ───────────────────────────────────────
    int dfs(int src); // devuelve nodos visitados
    std::vector<int> tarjanArticulationPoints();

    void clear();
};

#endif
