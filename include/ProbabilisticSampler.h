#ifndef PROBABILISTIC_SAMPLER_H
#define PROBABILISTIC_SAMPLER_H

#include <vector>
#include <string>
#include <map>
#include "Listing.h"
#include "Review.h"

class ProbabilisticSampler {
public:
    struct Estimation {
        double estimatedValue;
        double realValue;
        double absoluteBias;
        double relativeErrorPct;
        double ciLow;   // intervalo de confianza 95%
        double ciHigh;
        int sampleSize;
        std::string method;
    };

    // --- Muestreo simple ---
    static Estimation simpleRandomSampling(const std::vector<Listing>& listings,
                                            int sampleSize,
                                            const std::string& field); // "price" o "rating"

    // --- Muestreo estratificado por room_type ---
    static Estimation stratifiedSampling(const std::vector<Listing>& listings,
                                          int sampleSize,
                                          const std::string& field);

    // --- Reservoir Sampling (para flujos) ---
    static Estimation reservoirSampling(const std::vector<Listing>& listings,
                                         int reservoirSize,
                                         const std::string& field);

    // --- Monte Carlo clasico ---
    static Estimation monteCarloClassic(const std::vector<Listing>& listings,
                                         int numSamples,
                                         const std::string& field);

    // --- Monte Carlo con muestreo por importancia ---
    // (importance = proporcional a number_of_reviews para ponderar listings populares)
    static Estimation monteCarloImportance(const std::vector<Listing>& listings,
                                            int numSamples,
                                            const std::string& field);

    // --- Las Vegas: garantiza correctitud, varia el tiempo ---
    // (busqueda aleatoria hasta encontrar un valor que cumpla condicion)
    static Estimation lasVegasMethod(const std::vector<Listing>& listings,
                                      int maxAttempts,
                                      const std::string& field);

    // --- Distribucion estimada de room_type ---
    static std::map<std::string, double> estimateRoomTypeDistribution(
        const std::vector<Listing>& listings, int sampleSize);

    // --- Distribucion temporal de reviews (Monte Carlo) ---
    static std::map<std::string, double> estimateReviewMonthDistribution(
        const std::vector<Review>& reviews, int sampleSize);

private:
    static double extractField(const Listing& l, const std::string& field);
    static double realMean(const std::vector<Listing>& listings, const std::string& field);
};

#endif
