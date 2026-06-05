#ifndef QUERY_MANAGER_H
#define QUERY_MANAGER_H

#include "DataLoader.h"
#include "SortingEngine.h"
#include "TextSearchEngine.h"
#include "HashIndex.h"
#include "ProbabilisticSampler.h"
#include "MetricsCollector.h"
#include "GraphEngine.h"
#include "RangeEngine.h"
#include <memory>

class QueryManager {
private:
    DataLoader& loader;
    MetricsCollector& metrics;

public:
    QueryManager(DataLoader& dl, MetricsCollector& mc);

    // --- M1: Pruebas de ordenamiento ---
    void runSortingBenchmark(SortField field, const std::vector<int>& sizes);
    void runBinarySearchBenchmark(SortField field, int numQueries);

    // --- M2: Pruebas de busqueda textual ---
    void runTextSearchBenchmark(const std::string& pattern, TextField field);
    void runReviewSearchBenchmark(const std::string& pattern);
    void runHashIndexBenchmark(const std::vector<double>& loadFactors);

    // --- M3: Pruebas probabilisticas ---
    void runSamplingBenchmark(const std::string& fieldName,
                              const std::vector<int>& sampleSizes);
    void runMonteCarloBenchmark(const std::string& fieldName,
                                 const std::vector<int>& sampleSizes);

    // --- M4: Grafos ---
    void runProximityGraphBenchmark(const std::vector<int>& sizes);
    void runNeighbourhoodGraphBenchmark();
    void runDFSTarjanBenchmark();

    // --- M5: Rangos ---
    void runRangeBenchmark(const std::string& field, int numQueries);
    void runCalendarRangeBenchmark(int numOps);
};

#endif
