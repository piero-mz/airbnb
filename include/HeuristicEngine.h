#ifndef HEURISTIC_ENGINE_H
#define HEURISTIC_ENGINE_H

#include <vector>
#include <string>
#include <functional>
#include "Listing.h"

class HeuristicEngine {
public:
    struct Item {
        int    id;
        double weight;
        double value;
        std::string name;
    };

    struct Solution {
        std::vector<int> selected;
        double totalValue;
        double totalWeight;
        double timeMs;
        std::string algorithm;
    };

    static std::vector<Item> toItems(const std::vector<Listing>& listings,
                                     const std::string& weightField = "minimum_nights",
                                     const std::string& valueField  = "rating",
                                     int maxItems = 0);

    static Solution greedyKnapsack(std::vector<Item> items, double capacity);
    static Solution knapsack01DP(const std::vector<Item>& items, int capacity);
    static Solution backtrackingKnapsack(const std::vector<Item>& items, int capacity);
    static Solution branchAndBound(std::vector<Item> items, int capacity);

    static std::vector<std::string> greedySetCover(const std::vector<Listing>& listings);
    static std::vector<int> greedyVertexCover(int numNodes,
                                               const std::vector<std::pair<int,int>>& edges);

    static double solutionQuality(const Solution& sol, double optimalValue);
    static void   printSolution(const Solution& sol, const std::vector<Item>& items, int maxShow = 5);

private:
    static void btHelper(const std::vector<Item>& items, int capacity,
                         int idx, double curW, double curV,
                         std::vector<int>& curSel, Solution& best);
    static double upperBound(const std::vector<Item>& items, int idx,
                              double remW, double curV);
};

#endif
