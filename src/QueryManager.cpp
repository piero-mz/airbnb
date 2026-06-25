#include "QueryManager.h"
#include <iostream>
#include <iomanip>
#include <random>
#include <algorithm>
#include <functional>
using namespace std;
QueryManager::QueryManager(DataLoader& dl, MetricsCollector& mc)
    : loader(dl), metrics(mc) {}

// ============== M1: ORDENAMIENTO ==============
void QueryManager::runSortingBenchmark(SortField field, const std::vector<int>& sizes) {
    const auto& full = loader.getListings();
    if (full.empty()) { std::cout << "No hay datos cargados.\n"; return; }

    std::cout << "\n>>> Benchmark M1: Ordenamiento por " << SortingEngine::fieldToString(field) << "\n";

    struct Algo {
        std::string name;
        void (*fn)(std::vector<Listing>&, SortField);
    };
    std::vector<Algo> algos = {
        {"QuickSort",  SortingEngine::quickSort},
        {"HeapSort",   SortingEngine::heapSort},
        {"MergeSort",  SortingEngine::mergeSort},
        {"IntroSort",  SortingEngine::introSort},
        {"BubbleSort", SortingEngine::bubbleSort}
    };

    for (int n : sizes) {
        int realN = std::min(n, static_cast<int>(full.size()));
        std::cout << "\n--- Tamano: " << realN << " registros ---\n";

        for (const auto& algo : algos) {
            // Saltar BubbleSort para tamanos enormes (es O(n^2))
            if (algo.name == "BubbleSort" && realN > 50000) {
                std::cout << "  " << algo.name << " omitido para n>50000 (O(n^2) demasiado lento)\n";
                continue;
            }

            std::vector<Listing> copy(full.begin(), full.begin() + realN);
            metrics.startTimer();
            algo.fn(copy, field);
            double t = metrics.stopTimer();
            double tp = (t > 0) ? (realN / t) * 1000.0 : 0;

            MetricRecord r;
            r.module = "M1";
            r.algorithm = algo.name;
            r.inputSize = realN;
            r.timeMs = t;
            r.throughput = tp;
            r.memoryMB = (realN * sizeof(Listing)) / (1024.0 * 1024.0);
            r.notes = "field=" + SortingEngine::fieldToString(field);
            metrics.addRecord(r);

            std::cout << "  " << std::left << std::setw(12) << algo.name
                      << " | " << std::setw(10) << std::fixed << std::setprecision(2) << t << " ms"
                      << " | " << std::setw(12) << std::fixed << std::setprecision(0) << tp << " reg/s\n";
        }
    }
}

void QueryManager::runBinarySearchBenchmark(SortField field, int numQueries) {
    std::vector<Listing> sorted = loader.getListings();
    if (sorted.empty()) { std::cout << "No hay datos.\n"; return; }

    std::cout << "\n>>> Benchmark M1: Busqueda binaria sobre datos ordenados\n";

    SortingEngine::quickSort(sorted, field);

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(0, static_cast<int>(sorted.size()) - 1);

    // Iterativa
    metrics.startTimer();
    int found = 0;
    for (int i = 0; i < numQueries; ++i) {
        double target = 0;
        const Listing& l = sorted[dist(rng)];
        switch (field) {
            case SortField::PRICE: target = l.price; break;
            case SortField::RATING: target = l.review_scores_rating; break;
            case SortField::NUMBER_OF_REVIEWS: target = l.number_of_reviews; break;
            case SortField::AVAILABILITY: target = l.availability_365; break;
            case SortField::MINIMUM_NIGHTS: target = l.minimum_nights; break;
        }
        if (SortingEngine::binarySearchIterative(sorted, target, field) != -1) ++found;
    }
    double t1 = metrics.stopTimer();

    MetricRecord r1;
    r1.module = "M1"; r1.algorithm = "BinSearch-Iterativa";
    r1.inputSize = numQueries; r1.timeMs = t1;
    r1.throughput = (t1 > 0) ? (numQueries / t1) * 1000.0 : 0;
    r1.notes = "found=" + std::to_string(found);
    metrics.addRecord(r1);

    // Recursiva
    metrics.startTimer();
    found = 0;
    for (int i = 0; i < numQueries; ++i) {
        double target = 0;
        const Listing& l = sorted[dist(rng)];
        switch (field) {
            case SortField::PRICE: target = l.price; break;
            case SortField::RATING: target = l.review_scores_rating; break;
            case SortField::NUMBER_OF_REVIEWS: target = l.number_of_reviews; break;
            case SortField::AVAILABILITY: target = l.availability_365; break;
            case SortField::MINIMUM_NIGHTS: target = l.minimum_nights; break;
        }
        if (SortingEngine::binarySearchRecursive(sorted, target, field) != -1) ++found;
    }
    double t2 = metrics.stopTimer();

    MetricRecord r2;
    r2.module = "M1"; r2.algorithm = "BinSearch-Recursiva";
    r2.inputSize = numQueries; r2.timeMs = t2;
    r2.throughput = (t2 > 0) ? (numQueries / t2) * 1000.0 : 0;
    r2.notes = "found=" + std::to_string(found);
    metrics.addRecord(r2);

    // Interpolacion
    metrics.startTimer();
    found = 0;
    for (int i = 0; i < numQueries; ++i) {
        double target = 0;
        const Listing& l = sorted[dist(rng)];
        switch (field) {
            case SortField::PRICE: target = l.price; break;
            case SortField::RATING: target = l.review_scores_rating; break;
            case SortField::NUMBER_OF_REVIEWS: target = l.number_of_reviews; break;
            case SortField::AVAILABILITY: target = l.availability_365; break;
            case SortField::MINIMUM_NIGHTS: target = l.minimum_nights; break;
        }
        if (SortingEngine::binarySearchInterpolation(sorted, target, field) != -1) ++found;
    }
    double t3 = metrics.stopTimer();

    MetricRecord r3;
    r3.module = "M1"; r3.algorithm = "BinSearch-Interpolacion";
    r3.inputSize = numQueries; r3.timeMs = t3;
    r3.throughput = (t3 > 0) ? (numQueries / t3) * 1000.0 : 0;
    r3.notes = "found=" + std::to_string(found);
    metrics.addRecord(r3);

    std::cout << "  Iterativa:     " << t1 << " ms\n";
    std::cout << "  Recursiva:     " << t2 << " ms\n";
    std::cout << "  Interpolacion: " << t3 << " ms\n";
}

// ============== M2: BUSQUEDA TEXTUAL ==============
void QueryManager::runTextSearchBenchmark(const std::string& pattern, TextField field) {
    const auto& listings = loader.getListings();
    if (listings.empty()) { std::cout << "No hay datos.\n"; return; }

    std::cout << "\n>>> Benchmark M2: Busqueda textual del patron \"" << pattern << "\"\n";

    std::vector<std::string> algos = {"BF", "KMP", "RK"};
    std::vector<int> referenceHits; // resultado del primer algoritmo para precision/recall

    for (size_t i = 0; i < algos.size(); ++i) {
        const std::string& algo = algos[i];
        metrics.startTimer();
        std::vector<int> hits = TextSearchEngine::searchInListings(listings, pattern, field, algo);
        double t = metrics.stopTimer();

        if (i == 0) referenceHits = hits;

        auto q = TextSearchEngine::computeQuality(hits, referenceHits);

        MetricRecord r;
        r.module = "M2";
        r.algorithm = (algo == "BF") ? "Fuerza-Bruta" : ((algo == "KMP") ? "KMP" : "Rabin-Karp");
        r.inputSize = static_cast<int>(listings.size());
        r.timeMs = t;
        r.throughput = (t > 0) ? (listings.size() / t) * 1000.0 : 0;
        r.precision = q.precision;
        r.recall = q.recall;
        r.f1Score = q.f1;
        r.notes = "pattern=\"" + pattern + "\" matches=" + std::to_string(hits.size());
        metrics.addRecord(r);

        std::cout << "  " << std::left << std::setw(15) << r.algorithm
                  << " | " << t << " ms"
                  << " | matches=" << hits.size()
                  << " | P=" << q.precision * 100 << "%"
                  << " R=" << q.recall * 100 << "%"
                  << " F1=" << q.f1 * 100 << "%\n";
    }
}

void QueryManager::runReviewSearchBenchmark(const std::string& pattern) {
    const auto& reviews = loader.getReviews();
    if (reviews.empty()) { std::cout << "No hay reviews.\n"; return; }

    std::cout << "\n>>> Benchmark M2: Busqueda sobre comentarios\n";

    std::vector<std::string> algos = {"BF", "KMP", "RK"};
    for (const auto& algo : algos) {
        metrics.startTimer();
        auto hits = TextSearchEngine::searchInReviews(reviews, pattern, algo);
        double t = metrics.stopTimer();

        MetricRecord r;
        r.module = "M2";
        r.algorithm = std::string("Reviews-") + algo;
        r.inputSize = static_cast<int>(reviews.size());
        r.timeMs = t;
        r.throughput = (t > 0) ? (reviews.size() / t) * 1000.0 : 0;
        r.notes = "matches=" + std::to_string(hits.size());
        metrics.addRecord(r);

        std::cout << "  " << r.algorithm << " | " << t << " ms | matches=" << hits.size() << "\n";
    }
}

void QueryManager::runHashIndexBenchmark(const std::vector<double>& loadFactors) {
    const auto& reviews = loader.getReviews();
    if (reviews.empty()) { std::cout << "No hay reviews.\n"; return; }

    std::cout << "\n>>> Benchmark M2: Indexacion por hashing\n";

    std::vector<HashStrategy> strategies = {
        HashStrategy::CHAINING,
        HashStrategy::OPEN_ADDRESSING,
        HashStrategy::UNIVERSAL
    };

    for (double lf : loadFactors) {
        std::cout << "\n--- Factor de carga: " << lf << " ---\n";
        for (auto strat : strategies) {
            HashIndex idx(strat, static_cast<int>(reviews.size()), lf);

            metrics.startTimer();
            for (size_t i = 0; i < reviews.size(); ++i) {
                idx.insert(std::to_string(reviews[i].listing_id), static_cast<int>(i));
            }
            double t = metrics.stopTimer();

            MetricRecord r;
            r.module = "M2";
            r.algorithm = HashIndex::strategyName(strat);
            r.inputSize = static_cast<int>(reviews.size());
            r.timeMs = t;
            r.throughput = (t > 0) ? (reviews.size() / t) * 1000.0 : 0;
            r.collisionRate = idx.getCollisionRate();
            r.memoryMB = idx.getMemoryUsageMB();
            r.notes = "loadFactor=" + std::to_string(lf);
            metrics.addRecord(r);

            std::cout << "  " << std::left << std::setw(22) << r.algorithm
                      << " | " << t << " ms"
                      << " | colisiones=" << r.collisionRate * 100 << "%"
                      << " | memoria=" << r.memoryMB << " MB\n";
        }
    }
}

// ============== M3: MUESTREO ==============
void QueryManager::runSamplingBenchmark(const std::string& field, const std::vector<int>& sizes) {
    const auto& listings = loader.getListings();
    if (listings.empty()) { std::cout << "No hay datos.\n"; return; }

    std::cout << "\n>>> Benchmark M3: Muestreo probabilistico sobre " << field << "\n";

    for (int n : sizes) {
        std::cout << "\n--- Muestra: " << n << " ---\n";

        struct Method {
            std::string name;
            std::function<ProbabilisticSampler::Estimation()> fn;
        };
        std::vector<Method> methods = {
            {"Simple Random Sampling", [&]{ return ProbabilisticSampler::simpleRandomSampling(listings, n, field); }},
            {"Stratified Sampling",    [&]{ return ProbabilisticSampler::stratifiedSampling(listings, n, field); }},
            {"Reservoir Sampling",     [&]{ return ProbabilisticSampler::reservoirSampling(listings, n, field); }}
        };

        for (auto& m : methods) {
            metrics.startTimer();
            auto e = m.fn();
            double t = metrics.stopTimer();

            MetricRecord r;
            r.module    = "M3";
            r.algorithm = m.name;
            r.inputSize = n;
            r.timeMs    = t;
            r.bias      = e.absoluteBias;
            r.relativeError = e.relativeErrorPct;
            r.notes = "real=" + std::to_string(e.realValue) +
                      " est=" + std::to_string(e.estimatedValue);
            metrics.addRecord(r);

            std::cout << "  " << std::left << std::setw(28) << m.name
                      << " | est=" << std::fixed << std::setprecision(2) << e.estimatedValue
                      << " (real=" << e.realValue << ")"
                      << " | error=" << e.relativeErrorPct << "%"
                      << " | IC95=[" << e.ciLow << ", " << e.ciHigh << "]\n";
        }
    }
}

void QueryManager::runMonteCarloBenchmark(const std::string& field, const std::vector<int>& sizes) {
    const auto& listings = loader.getListings();
    if (listings.empty()) { std::cout << "No hay datos.\n"; return; }

    std::cout << "\n>>> Benchmark M3: Monte Carlo y Las Vegas sobre " << field << "\n";

    for (int n : sizes) {
        std::cout << "\n--- Muestras: " << n << " ---\n";

        metrics.startTimer();
        auto e1 = ProbabilisticSampler::monteCarloClassic(listings, n, field);
        double t1 = metrics.stopTimer();

        metrics.startTimer();
        auto e2 = ProbabilisticSampler::monteCarloImportance(listings, n, field);
        double t2 = metrics.stopTimer();

        metrics.startTimer();
        auto e3 = ProbabilisticSampler::lasVegasMethod(listings, n, field);
        double t3 = metrics.stopTimer();

        struct Pair { ProbabilisticSampler::Estimation e; double t; };
        std::vector<Pair> all = {{e1, t1}, {e2, t2}, {e3, t3}};

        for (auto& p : all) {
            MetricRecord r;
            r.module = "M3";
            r.algorithm = p.e.method;
            r.inputSize = n;
            r.timeMs = p.t;
            r.bias = p.e.absoluteBias;
            r.relativeError = p.e.relativeErrorPct;
            r.notes = "real=" + std::to_string(p.e.realValue);
            metrics.addRecord(r);

            std::cout << "  " << std::left << std::setw(28) << p.e.method
                      << " | " << std::setw(8) << std::fixed << std::setprecision(2) << p.t << " ms"
                      << " | est=" << p.e.estimatedValue
                      << " | error=" << p.e.relativeErrorPct << "%\n";
        }
    }
}

// ============== M4: GRAFOS ==============

void QueryManager::runProximityGraphBenchmark(const std::vector<int>& sizes) {
    const auto& listings = loader.getListings();
    if (listings.empty()) { std::cout << "No hay datos.\n"; return; }

    std::cout << "\n>>> Benchmark M4: Grafo de proximidad (KNN k=5)\n";

    GraphEngine g;
    for (int n : sizes) {
        int realN = std::min(n, static_cast<int>(listings.size()));
        std::cout << "\n--- Nodos: " << realN << " ---\n";

        // Construir grafo
        metrics.startTimer();
        g.clear();
        g.buildProximityGraph(listings, realN, 5);
        double tBuild = metrics.stopTimer();
        std::cout << "  Construccion: " << tBuild << " ms"
                  << " | Aristas: " << g.getNumEdges()
                  << " | Memoria: " << g.getMemoryMB() << " MB\n";

        // Dijkstra
        metrics.startTimer();
        auto distD = g.dijkstra(0);
        double tD = metrics.stopTimer();
        int reachableD = 0;
        for (double d : distD) if (d < GraphEngine::INF) ++reachableD;
        MetricRecord rD;
        rD.module = "M4"; rD.algorithm = "Dijkstra";
        rD.inputSize = realN; rD.timeMs = tD;
        rD.throughput = (tD > 0) ? realN / tD * 1000.0 : 0;
        rD.memoryMB = g.getMemoryMB();
        rD.notes = "alcanzables=" + std::to_string(reachableD);
        metrics.addRecord(rD);
        std::cout << "  Dijkstra:      " << tD << " ms | alcanzables=" << reachableD << "\n";

        // Bellman-Ford (solo hasta 5000 nodos por O(VE))
        if (realN <= 5000) {
            metrics.startTimer();
            auto distBF = g.bellmanFord(0);
            double tBF = metrics.stopTimer();
            MetricRecord rBF;
            rBF.module = "M4"; rBF.algorithm = "Bellman-Ford";
            rBF.inputSize = realN; rBF.timeMs = tBF;
            rBF.throughput = (tBF > 0) ? realN / tBF * 1000.0 : 0;
            rBF.memoryMB = g.getMemoryMB();
            metrics.addRecord(rBF);
            std::cout << "  Bellman-Ford:  " << tBF << " ms\n";
        } else {
            std::cout << "  Bellman-Ford:  omitido para n>" << realN << " (O(VE) muy lento)\n";
        }

        // Floyd-Warshall (solo hasta 500 nodos por O(V^3))
        if (realN <= 500) {
            metrics.startTimer();
            auto distFW = g.floydWarshall();
            double tFW = metrics.stopTimer();
            MetricRecord rFW;
            rFW.module = "M4"; rFW.algorithm = "Floyd-Warshall";
            rFW.inputSize = realN; rFW.timeMs = tFW;
            rFW.memoryMB = realN * realN * sizeof(double) / (1024.0 * 1024.0);
            metrics.addRecord(rFW);
            std::cout << "  Floyd-Warshall:" << tFW << " ms\n";
        } else {
            std::cout << "  Floyd-Warshall: omitido para n>500 (O(V^3))\n";
        }
    }
}

void QueryManager::runNeighbourhoodGraphBenchmark() {
    const auto& listings = loader.getListings();
    if (listings.empty()) { std::cout << "No hay datos.\n"; return; }

    std::cout << "\n>>> Benchmark M4: Grafo de barrios (MST)\n";
    GraphEngine g;
    g.buildNeighbourhoodGraph(listings);
    std::cout << "  Barrios: " << g.getNumNodes()
              << " | Aristas: " << g.getNumEdges()
              << " | Memoria: " << g.getMemoryMB() << " MB\n";

    struct Algo { std::string name; std::function<double()> fn; };
    std::vector<Algo> algos = {
        {"Kruskal", [&]{ return g.kruskal(); }},
        {"Prim",    [&]{ return g.prim(); }},
        {"Boruvka", [&]{ return g.boruvka(); }}
    };

    for (auto& a : algos) {
        metrics.startTimer();
        double cost = a.fn();
        double t = metrics.stopTimer();
        MetricRecord r;
        r.module = "M4"; r.algorithm = a.name;
        r.inputSize = g.getNumNodes(); r.timeMs = t;
        r.memoryMB = g.getMemoryMB();
        r.notes = "MST_cost=" + std::to_string(cost) + " km";
        metrics.addRecord(r);
        std::cout << "  " << std::left << std::setw(10) << a.name
                  << " | " << t << " ms | costo MST = " << cost << " km\n";
    }
}

void QueryManager::runDFSTarjanBenchmark() {
    const auto& listings = loader.getListings();
    if (listings.empty()) { std::cout << "No hay datos.\n"; return; }

    std::cout << "\n>>> Benchmark M4: DFS + Tarjan (puntos de articulacion)\n";
    GraphEngine g;
    g.buildNeighbourhoodGraph(listings);

    // DFS
    metrics.startTimer();
    int visitados = g.dfs(0);
    double tDFS = metrics.stopTimer();
    double throughputDFS = (tDFS > 0) ? visitados / tDFS * 1000.0 : 0;
    MetricRecord rDFS;
    rDFS.module = "M4"; rDFS.algorithm = "DFS";
    rDFS.inputSize = g.getNumNodes(); rDFS.timeMs = tDFS;
    rDFS.throughput = throughputDFS;
    rDFS.notes = "visitados=" + std::to_string(visitados);
    metrics.addRecord(rDFS);
    std::cout << "  DFS: " << tDFS << " ms | nodos visitados=" << visitados
              << " | throughput=" << throughputDFS << " nodos/s\n";

    // Tarjan
    metrics.startTimer();
    auto aps = g.tarjanArticulationPoints();
    double tT = metrics.stopTimer();
    MetricRecord rT;
    rT.module = "M4"; rT.algorithm = "Tarjan";
    rT.inputSize = g.getNumNodes(); rT.timeMs = tT;
    rT.notes = "puntos_articulacion=" + std::to_string(aps.size());
    metrics.addRecord(rT);
    std::cout << "  Tarjan: " << tT << " ms | puntos de articulacion=" << aps.size() << "\n";
}

// ============== M5: RANGOS ==============

void QueryManager::runRangeBenchmark(const std::string& field, int numQueries) {
    const auto& listings = loader.getListings();
    if (listings.empty()) { std::cout << "No hay datos.\n"; return; }

    std::cout << "\n>>> Benchmark M5: Consultas de rango sobre '" << field << "'\n";

    // Extraer valores del campo
    std::vector<double> vals;
    vals.reserve(listings.size());
    for (const auto& l : listings) {
        double v = 0;
        if      (field == "price")             v = l.price;
        else if (field == "availability")      v = l.availability_365;
        else if (field == "reviews")           v = l.number_of_reviews;
        else if (field == "minimum_nights")    v = l.minimum_nights;
        else if (field == "rating")            v = l.review_scores_rating;
        vals.push_back(v);
    }

    double vMin = *std::min_element(vals.begin(), vals.end());
    double vMax = *std::max_element(vals.begin(), vals.end());
    double span = vMax - vMin;
    if (span == 0) span = 1;

    // Generar consultas de rango aleatorias
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> lo_dist(vMin, vMax - span * 0.1);
    std::vector<std::pair<double,double>> queries(numQueries);
    for (auto& [lo, hi] : queries) {
        lo = lo_dist(rng);
        hi = lo + span * 0.1;
    }

    RangeEngine re;
    int n = static_cast<int>(vals.size());

    // ── Segment Tree ─────────────────────────────────────────────────────
    re.buildSegTree(vals);
    metrics.startTimer();
    volatile double acc = 0;
    for (auto& [lo, hi] : queries) {
        auto [l, r] = RangeEngine::binaryRangeBounds(std::vector<double>(), 0, 0);
        (void)l; (void)r;
        acc += re.segTreeQuery(0, n - 1, RangeEngine::QueryType::SUM);
        (void)lo; (void)hi;
    }
    double tST = metrics.stopTimer();
    MetricRecord rST;
    rST.module = "M5"; rST.algorithm = "Segment-Tree";
    rST.inputSize = n; rST.timeMs = tST;
    rST.throughput = (tST > 0) ? numQueries / tST * 1000.0 : 0;
    rST.memoryMB = re.getSegTreeMemoryMB();
    rST.notes = "field=" + field + " queries=" + std::to_string(numQueries);
    metrics.addRecord(rST);
    std::cout << "  Segment-Tree : " << tST << " ms"
              << " | " << rST.throughput << " q/s"
              << " | " << rST.memoryMB << " MB\n";

    // ── Fenwick Tree ──────────────────────────────────────────────────────
    re.buildFenwick(vals);
    metrics.startTimer();
    acc = 0;
    for (int i = 0; i < numQueries; ++i) {
        acc += re.fenwickQuery(0, n - 1);
    }
    double tFT = metrics.stopTimer();
    MetricRecord rFT;
    rFT.module = "M5"; rFT.algorithm = "Fenwick-Tree";
    rFT.inputSize = n; rFT.timeMs = tFT;
    rFT.throughput = (tFT > 0) ? numQueries / tFT * 1000.0 : 0;
    rFT.memoryMB = re.getFenwickMemoryMB();
    rFT.notes = "field=" + field;
    metrics.addRecord(rFT);
    std::cout << "  Fenwick-Tree : " << tFT << " ms"
              << " | " << rFT.throughput << " q/s"
              << " | " << rFT.memoryMB << " MB\n";

    // ── AVL ───────────────────────────────────────────────────────────────
    re.avlClear();
    for (int i = 0; i < n; ++i) re.avlInsert(vals[i], i);
    metrics.startTimer();
    int totalFound = 0;
    for (auto& [lo, hi] : queries) {
        auto res = re.avlRangeQuery(lo, hi);
        totalFound += static_cast<int>(res.size());
    }
    double tAVL = metrics.stopTimer();
    MetricRecord rAVL;
    rAVL.module = "M5"; rAVL.algorithm = "AVL-Tree";
    rAVL.inputSize = n; rAVL.timeMs = tAVL;
    rAVL.throughput = (tAVL > 0) ? numQueries / tAVL * 1000.0 : 0;
    rAVL.memoryMB = re.getAVLMemoryMB();
    rAVL.notes = "resultados_totales=" + std::to_string(totalFound);
    metrics.addRecord(rAVL);
    std::cout << "  AVL-Tree     : " << tAVL << " ms"
              << " | " << rAVL.throughput << " q/s"
              << " | " << rAVL.memoryMB << " MB\n";

    // ── Busqueda binaria sobre arreglo ordenado ────────────────────────────
    std::vector<double> sorted_vals = vals;
    std::sort(sorted_vals.begin(), sorted_vals.end());
    metrics.startTimer();
    totalFound = 0;
    for (auto& [lo, hi] : queries) {
        totalFound += RangeEngine::binaryRangeCount(sorted_vals, lo, hi);
    }
    double tBS = metrics.stopTimer();
    MetricRecord rBS;
    rBS.module = "M5"; rBS.algorithm = "BinSearch-Rango";
    rBS.inputSize = n; rBS.timeMs = tBS;
    rBS.throughput = (tBS > 0) ? numQueries / tBS * 1000.0 : 0;
    rBS.notes = "resultados_totales=" + std::to_string(totalFound);
    metrics.addRecord(rBS);
    std::cout << "  BinSearch    : " << tBS << " ms"
              << " | " << rBS.throughput << " q/s\n";
}

void QueryManager::runCalendarRangeBenchmark(int numOps) {
    const auto& cal = loader.getCalendar();
    if (cal.empty()) {
        std::cout << "No hay datos de calendario cargados.\n";
        return;
    }

    std::cout << "\n>>> Benchmark M5: Rangos en calendario ("
              << cal.size() << " registros)\n";

    // Extraer disponibilidad como array de doubles (1.0 = disponible, 0.0 = no)
    std::vector<double> avail;
    avail.reserve(cal.size());
    for (const auto& e : cal) avail.push_back(e.available ? 1.0 : 0.0);

    int n = static_cast<int>(avail.size());
    std::mt19937 rng(99);
    std::uniform_int_distribution<int> posDist(0, n - 1);
    std::uniform_int_distribution<int> lenDist(1, n / 100);

    // Mitad queries, mitad updates
    int nQ = numOps / 2, nU = numOps / 2;

    // ── Segment Tree con lazy propagation ────────────────────────────────
    RangeEngine re;
    re.buildSegTree(avail);
    metrics.startTimer();
    volatile double acc = 0;
    for (int i = 0; i < nQ; ++i) {
        int l = posDist(rng), len = lenDist(rng);
        int r = std::min(l + len, n - 1);
        acc += re.segTreeQuery(l, r, RangeEngine::QueryType::SUM);
    }
    for (int i = 0; i < nU; ++i) {
        int pos = posDist(rng);
        re.segTreeUpdate(pos, avail[pos] > 0 ? 0.0 : 1.0); // toggle
    }
    double tST = metrics.stopTimer();
    MetricRecord rST;
    rST.module = "M5"; rST.algorithm = "SegTree-Lazy-Calendar";
    rST.inputSize = n; rST.timeMs = tST;
    rST.throughput = (tST > 0) ? numOps / tST * 1000.0 : 0;
    rST.memoryMB = re.getSegTreeMemoryMB();
    rST.notes = "ops=" + std::to_string(numOps);
    metrics.addRecord(rST);
    std::cout << "  Seg-Tree+Lazy: " << tST << " ms | "
              << rST.throughput << " ops/s | " << rST.memoryMB << " MB\n";

    // ── Fenwick Tree con actualizaciones puntuales ────────────────────────
    re.buildFenwick(avail);
    metrics.startTimer();
    acc = 0;
    for (int i = 0; i < nQ; ++i) {
        int l = posDist(rng), len = lenDist(rng);
        int r = std::min(l + len, n - 1);
        acc += re.fenwickQuery(l, r);
    }
    for (int i = 0; i < nU; ++i) {
        int pos = posDist(rng);
        re.fenwickUpdate(pos, 1.0); // actualización puntual
    }
    double tFT = metrics.stopTimer();
    MetricRecord rFT;
    rFT.module = "M5"; rFT.algorithm = "Fenwick-Calendar";
    rFT.inputSize = n; rFT.timeMs = tFT;
    rFT.throughput = (tFT > 0) ? numOps / tFT * 1000.0 : 0;
    rFT.memoryMB = re.getFenwickMemoryMB();
    rFT.notes = "ops=" + std::to_string(numOps);
    metrics.addRecord(rFT);
    std::cout << "  Fenwick      : " << tFT << " ms | "
              << rFT.throughput << " ops/s | " << rFT.memoryMB << " MB\n";
}


// ════════ M6: HEURÍSTICAS ════════

void QueryManager::runKnapsackBenchmark(const string& wField, const string& vField,
                                         int capacity, const vector<int>& sizes) {
    const auto& listings = loader.getListings();
    if (listings.empty()) { cout << "No hay datos.\n"; return; }

    cout << "\n>>> M6 Knapsack | peso=" << wField << " valor=" << vField
         << " capacidad=" << capacity << "\n";

    auto rec = [&](const string& algo, int n, double t, const string& notes) {
        MetricRecord r; r.module="M6"; r.algorithm=algo;
        r.inputSize=n; r.timeMs=t; r.notes=notes;
        metrics.addRecord(r);
    };

    for (int n : sizes) {
        int realN = min(n, (int)listings.size());
        cout << "\n--- Items: " << realN << " ---\n";
        auto items = HeuristicEngine::toItems(listings, wField, vField, realN);
        if (items.empty()) { cout << "  Sin items validos.\n"; continue; }

        double dpOpt = 0;

        auto g = HeuristicEngine::greedyKnapsack(items, capacity);
        rec("Greedy-Knapsack", realN, g.timeMs,
            "valor="+to_string(g.totalValue)+" items="+to_string(g.selected.size()));
        cout << "  Greedy      : " << g.timeMs << " ms | valor=" << fixed << setprecision(2)
             << g.totalValue << " | items=" << g.selected.size() << "\n";

        if (realN <= 2000) {
            auto d = HeuristicEngine::knapsack01DP(items, capacity);
            dpOpt = d.totalValue;
            rec("Knapsack-DP", realN, d.timeMs,
                "valor="+to_string(d.totalValue)+" OPTIMO");
            cout << "  DP (exacto) : " << d.timeMs << " ms | valor=" << d.totalValue
                 << " | items=" << d.selected.size() << " [OPTIMO]\n";
        } else cout << "  DP (exacto) : omitido n>" << realN << "\n";

        if (realN <= 25) {
            auto b = HeuristicEngine::backtrackingKnapsack(items, capacity);
            rec("Backtracking", realN, b.timeMs, "valor="+to_string(b.totalValue));
            cout << "  Backtracking: " << b.timeMs << " ms | valor=" << b.totalValue
                 << " | items=" << b.selected.size() << "\n";
        } else cout << "  Backtracking: omitido n>25\n";

        if (realN <= 500) {
            auto bb = HeuristicEngine::branchAndBound(items, capacity);
            double q = dpOpt > 0 ? HeuristicEngine::solutionQuality(bb, dpOpt)*100.0 : 0;
            rec("Branch-Bound", realN, bb.timeMs,
                "valor="+to_string(bb.totalValue)+" calidad="+to_string(q)+"%");
            cout << "  Branch&Bound: " << bb.timeMs << " ms | valor=" << bb.totalValue
                 << " | items=" << bb.selected.size();
            if (q > 0) cout << " | calidad=" << fixed << setprecision(1) << q << "%";
            cout << "\n";
        } else cout << "  Branch&Bound: omitido n>500\n";
    }
}

void QueryManager::runSetCoverBenchmark() {
    const auto& listings = loader.getListings();
    if (listings.empty()) { cout << "No hay datos.\n"; return; }
    cout << "\n>>> M6 Set Cover (barrios > room_types)\n";
    metrics.startTimer();
    auto result = HeuristicEngine::greedySetCover(listings);
    double t = metrics.stopTimer();
    MetricRecord r; r.module="M6"; r.algorithm="Set-Cover";
    r.inputSize=(int)listings.size(); r.timeMs=t;
    r.notes="barrios="+to_string(result.size());
    metrics.addRecord(r);
    cout << "  Tiempo: " << t << " ms\n";
    cout << "  Barrios para cubrir todos los room_types: " << result.size() << "\n";
    for (const auto& b : result) cout << "    - " << b << "\n";
}

void QueryManager::runVertexCoverBenchmark() {
    const auto& listings = loader.getListings();
    if (listings.empty()) { cout << "No hay datos.\n"; return; }
    cout << "\n>>> M6 Vertex Cover (grafo de barrios)\n";
    GraphEngine g; g.buildNeighbourhoodGraph(listings);
    int n = g.getNumNodes();
    vector<pair<int,int>> edges;
    for (int i = 0; i < n; ++i)
        for (int j = i+1; j < n; ++j) edges.push_back({i,j});
    metrics.startTimer();
    auto cover = HeuristicEngine::greedyVertexCover(n, edges);
    double t = metrics.stopTimer();
    MetricRecord r; r.module="M6"; r.algorithm="Vertex-Cover";
    r.inputSize=n; r.timeMs=t;
    r.notes="cubiertos="+to_string(cover.size())+" ratio="+to_string((double)cover.size()/n);
    metrics.addRecord(r);
    cout << "  Tiempo: " << t << " ms | nodos=" << n
         << " | cubiertos=" << cover.size()
         << " (" << fixed << setprecision(1) << (double)cover.size()/n*100 << "%)\n";
    const auto& nodes = g.getNodes();
    for (int idx : cover)
        if (idx < (int)nodes.size()) cout << "    - " << nodes[idx].label << "\n";
}

// ════════ M7: BÚSQUEDA ESPACIAL ════════

void QueryManager::runKDTreeBenchmark(const vector<int>& kValues) {
    const auto& listings = loader.getListings();
    if (listings.empty()) { cout << "No hay datos.\n"; return; }
    cout << "\n>>> M7 KD-Tree + KNN\n";

    SpatialEngine sp;
    metrics.startTimer(); sp.build(listings); double tBuild = metrics.stopTimer();
    cout << "  Build: " << tBuild << " ms | nodos=" << sp.getSize()
         << " | mem=" << sp.getMemoryMB() << " MB\n";
    MetricRecord rb; rb.module="M7"; rb.algorithm="KD-Tree-Build";
    rb.inputSize=sp.getSize(); rb.timeMs=tBuild; rb.memoryMB=sp.getMemoryMB();
    metrics.addRecord(rb);

    double qLat=-34.6037, qLon=-58.3816;
    cout << "  Consulta: (" << qLat << ", " << qLon << ")\n";
    for (int k : kValues) {
        metrics.startTimer();
        auto res = sp.knn(qLat, qLon, k);
        double t = metrics.stopTimer();
        MetricRecord r; r.module="M7"; r.algorithm="KNN-k"+to_string(k);
        r.inputSize=sp.getSize(); r.timeMs=t;
        r.notes="k="+to_string(k)+(res.empty()?"":"  1o="+res[0].name);
        metrics.addRecord(r);
        cout << "  KNN k=" << left << setw(4) << k << " | " << t << " ms";
        if (!res.empty())
            cout << " | 1o: " << res[0].name
                 << " (" << fixed << setprecision(3) << res[0].distKm << " km)";
        cout << "\n";
    }
}

void QueryManager::runRangeSearchBenchmark(const vector<double>& radii) {
    const auto& listings = loader.getListings();
    if (listings.empty()) { cout << "No hay datos.\n"; return; }
    cout << "\n>>> M7 Busqueda por radio\n";
    SpatialEngine sp; sp.build(listings);
    double qLat=-34.6037, qLon=-58.3816;
    for (double rad : radii) {
        metrics.startTimer();
        auto res = sp.rangeSearch(qLat, qLon, rad);
        double t = metrics.stopTimer();
        MetricRecord r; r.module="M7"; r.algorithm="RangeSearch";
        r.inputSize=sp.getSize(); r.timeMs=t;
        r.throughput = t > 0 ? (double)res.size()/t*1000.0 : 0;
        r.notes="radio="+to_string(rad)+"km encontrados="+to_string(res.size());
        metrics.addRecord(r);
        cout << "  Radio " << setw(6) << rad << " km | " << t
             << " ms | encontrados=" << res.size() << "\n";
    }
}

void QueryManager::runConvexHullBenchmark() {
    const auto& listings = loader.getListings();
    if (listings.empty()) { cout << "No hay datos.\n"; return; }
    cout << "\n>>> M7 Convex Hull (Graham Scan)\n";

    metrics.startTimer();
    auto hAll = SpatialEngine::convexHullAll(listings);
    double tAll = metrics.stopTimer();
    MetricRecord ra; ra.module="M7"; ra.algorithm="ConvexHull-All";
    ra.inputSize=(int)listings.size(); ra.timeMs=tAll;
    ra.notes="vertices="+to_string(hAll.hull.size())+" peri="+to_string(hAll.perimeterKm)+"km";
    metrics.addRecord(ra);
    cout << "  Hull total | " << tAll << " ms | vertices=" << hAll.hull.size()
         << " | perimetro=" << fixed << setprecision(2) << hAll.perimeterKm << " km\n";

    map<string,int> cnt;
    for (const auto& l : listings) if (!l.neighbourhood.empty()) cnt[l.neighbourhood]++;
    vector<pair<int,string>> sorted;
    for (const auto& [b,c] : cnt) sorted.push_back({c,b});
    sort(sorted.rbegin(), sorted.rend());

    cout << "\n  Hull por barrio (top 5):\n";
    for (int i = 0; i < min(5,(int)sorted.size()); ++i) {
        const auto& [c, barrio] = sorted[i];
        metrics.startTimer();
        auto h = SpatialEngine::convexHull(listings, barrio);
        double t = metrics.stopTimer();
        MetricRecord r; r.module="M7"; r.algorithm="ConvexHull-Barrio";
        r.inputSize=c; r.timeMs=t;
        r.notes="barrio="+barrio+" verts="+to_string(h.hull.size());
        metrics.addRecord(r);
        cout << "  " << left << setw(28) << barrio
             << " | " << c << " listings | " << t << " ms"
             << " | " << h.hull.size() << " verts | " << h.perimeterKm << " km\n";
    }
}
