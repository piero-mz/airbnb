#include "QueryManager.h"
#include <iostream>
#include <iomanip>
#include <random>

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
                std::cout << "  " << algo.name << " omitido para n>" << realN
                          << " (O(n^2) demasiado lento)\n";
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

        auto e1 = ProbabilisticSampler::simpleRandomSampling(listings, n, field);
        auto e2 = ProbabilisticSampler::stratifiedSampling(listings, n, field);
        auto e3 = ProbabilisticSampler::reservoirSampling(listings, n, field);

        std::vector<ProbabilisticSampler::Estimation> all = {e1, e2, e3};
        for (auto& e : all) {
            metrics.startTimer();
            // Re-medir tiempo individual de cada uno
            ProbabilisticSampler::Estimation re;
            if (e.method == "Simple Random Sampling")
                re = ProbabilisticSampler::simpleRandomSampling(listings, n, field);
            else if (e.method == "Stratified Sampling")
                re = ProbabilisticSampler::stratifiedSampling(listings, n, field);
            else
                re = ProbabilisticSampler::reservoirSampling(listings, n, field);
            double t = metrics.stopTimer();

            MetricRecord r;
            r.module = "M3";
            r.algorithm = e.method;
            r.inputSize = n;
            r.timeMs = t;
            r.bias = e.absoluteBias;
            r.relativeError = e.relativeErrorPct;
            r.notes = "real=" + std::to_string(e.realValue) +
                      " est=" + std::to_string(e.estimatedValue);
            metrics.addRecord(r);

            std::cout << "  " << std::left << std::setw(28) << e.method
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
