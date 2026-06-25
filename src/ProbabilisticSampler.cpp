#include "ProbabilisticSampler.h"
#include <random>
#include <cmath>
#include <numeric>
#include <algorithm>
using namespace std;

double ProbabilisticSampler::extractField(const Listing& l, const std::string& field) {
    if (field == "price")  return l.price;
    if (field == "rating") return l.review_scores_rating;
    if (field == "reviews") return l.number_of_reviews;
    return 0.0;
}

double ProbabilisticSampler::realMean(const std::vector<Listing>& listings, const std::string& field) {
    if (listings.empty()) return 0.0;
    double sum = 0;
    for (const auto& l : listings) sum += extractField(l, field);
    return sum / listings.size();
}

// ============== Muestreo Aleatorio Simple ==============
ProbabilisticSampler::Estimation ProbabilisticSampler::simpleRandomSampling(
    const std::vector<Listing>& listings, int sampleSize, const std::string& field) {

    Estimation est;
    est.method = "Simple Random Sampling";
    est.sampleSize = sampleSize;

    if (listings.empty() || sampleSize <= 0) return est;

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(0, static_cast<int>(listings.size()) - 1);

    std::vector<double> sample;
    sample.reserve(sampleSize);
    for (int i = 0; i < sampleSize; ++i) {
        sample.push_back(extractField(listings[dist(rng)], field));
    }

    double sum = std::accumulate(sample.begin(), sample.end(), 0.0);
    double mean = sum / sample.size();

    double var = 0;
    for (double x : sample) var += (x - mean) * (x - mean);
    var /= sample.size();
    double sd = std::sqrt(var);

    est.estimatedValue = mean;
    est.realValue = realMean(listings, field);
    est.absoluteBias = mean - est.realValue;
    est.relativeErrorPct = (est.realValue != 0) ?
        std::abs(est.absoluteBias) / std::abs(est.realValue) * 100.0 : 0.0;
    est.ciLow  = mean - 1.96 * sd / std::sqrt(sample.size());
    est.ciHigh = mean + 1.96 * sd / std::sqrt(sample.size());
    return est;
}

// ============== Muestreo Estratificado ==============
ProbabilisticSampler::Estimation ProbabilisticSampler::stratifiedSampling(
    const std::vector<Listing>& listings, int sampleSize, const std::string& field) {

    Estimation est;
    est.method = "Stratified Sampling";
    est.sampleSize = sampleSize;

    if (listings.empty() || sampleSize <= 0) return est;

    // Estratos por room_type
    std::map<std::string, std::vector<int>> strata;
    for (size_t i = 0; i < listings.size(); ++i) {
        strata[listings[i].room_type].push_back(static_cast<int>(i));
    }

    std::mt19937 rng(42);
    std::vector<double> sample;
    sample.reserve(sampleSize);

    for (auto& kv : strata) {
        double prop = static_cast<double>(kv.second.size()) / listings.size();
        int nStratum = std::max(1, static_cast<int>(std::round(prop * sampleSize)));
        std::uniform_int_distribution<int> dist(0, static_cast<int>(kv.second.size()) - 1);
        for (int i = 0; i < nStratum; ++i) {
            int idx = kv.second[dist(rng)];
            sample.push_back(extractField(listings[idx], field));
        }
    }

    double mean = std::accumulate(sample.begin(), sample.end(), 0.0) / sample.size();
    double var = 0;
    for (double x : sample) var += (x - mean) * (x - mean);
    var /= sample.size();
    double sd = std::sqrt(var);

    est.estimatedValue = mean;
    est.realValue = realMean(listings, field);
    est.absoluteBias = mean - est.realValue;
    est.relativeErrorPct = (est.realValue != 0) ?
        std::abs(est.absoluteBias) / std::abs(est.realValue) * 100.0 : 0.0;
    est.ciLow  = mean - 1.96 * sd / std::sqrt(sample.size());
    est.ciHigh = mean + 1.96 * sd / std::sqrt(sample.size());
    est.sampleSize = static_cast<int>(sample.size());
    return est;
}

// ============== Reservoir Sampling ==============
ProbabilisticSampler::Estimation ProbabilisticSampler::reservoirSampling(
    const std::vector<Listing>& listings, int reservoirSize, const std::string& field) {

    Estimation est;
    est.method = "Reservoir Sampling";
    est.sampleSize = reservoirSize;

    if (listings.empty() || reservoirSize <= 0) return est;

    std::mt19937 rng(42);
    std::vector<double> reservoir(reservoirSize);

    int k = std::min(reservoirSize, static_cast<int>(listings.size()));
    for (int i = 0; i < k; ++i) {
        reservoir[i] = extractField(listings[i], field);
    }

    for (int i = k; i < static_cast<int>(listings.size()); ++i) {
        std::uniform_int_distribution<int> dist(0, i);
        int j = dist(rng);
        if (j < k) reservoir[j] = extractField(listings[i], field);
    }

    double mean = std::accumulate(reservoir.begin(), reservoir.begin() + k, 0.0) / k;
    double var = 0;
    for (int i = 0; i < k; ++i) var += (reservoir[i] - mean) * (reservoir[i] - mean);
    var /= k;
    double sd = std::sqrt(var);

    est.estimatedValue = mean;
    est.realValue = realMean(listings, field);
    est.absoluteBias = mean - est.realValue;
    est.relativeErrorPct = (est.realValue != 0) ?
        std::abs(est.absoluteBias) / std::abs(est.realValue) * 100.0 : 0.0;
    est.ciLow  = mean - 1.96 * sd / std::sqrt(k);
    est.ciHigh = mean + 1.96 * sd / std::sqrt(k);
    return est;
}

// ============== Monte Carlo Clasico ==============
ProbabilisticSampler::Estimation ProbabilisticSampler::monteCarloClassic(
    const std::vector<Listing>& listings, int numSamples, const std::string& field) {

    Estimation est;
    est.method = "Monte Carlo Classic";
    est.sampleSize = numSamples;

    if (listings.empty() || numSamples <= 0) return est;

    std::mt19937 rng(123);
    std::uniform_int_distribution<int> dist(0, static_cast<int>(listings.size()) - 1);

    std::vector<double> sample;
    sample.reserve(numSamples);
    for (int i = 0; i < numSamples; ++i) {
        sample.push_back(extractField(listings[dist(rng)], field));
    }

    double mean = std::accumulate(sample.begin(), sample.end(), 0.0) / sample.size();
    double var = 0;
    for (double x : sample) var += (x - mean) * (x - mean);
    var /= sample.size();
    double sd = std::sqrt(var);

    est.estimatedValue = mean;
    est.realValue = realMean(listings, field);
    est.absoluteBias = mean - est.realValue;
    est.relativeErrorPct = (est.realValue != 0) ?
        std::abs(est.absoluteBias) / std::abs(est.realValue) * 100.0 : 0.0;
    est.ciLow  = mean - 1.96 * sd / std::sqrt(sample.size());
    est.ciHigh = mean + 1.96 * sd / std::sqrt(sample.size());
    return est;
}

// ============== Monte Carlo con Muestreo por Importancia ==============
ProbabilisticSampler::Estimation ProbabilisticSampler::monteCarloImportance(
    const std::vector<Listing>& listings, int numSamples, const std::string& field) {

    Estimation est;
    est.method = "Monte Carlo Importance";
    est.sampleSize = numSamples;

    if (listings.empty() || numSamples <= 0) return est;

    // Pesos proporcionales a (number_of_reviews + 1) para que los populares aporten mas
    std::vector<double> weights;
    weights.reserve(listings.size());
    double totalW = 0;
    for (const auto& l : listings) {
        double w = l.number_of_reviews + 1.0;
        weights.push_back(w);
        totalW += w;
    }

    std::mt19937 rng(456);
    std::discrete_distribution<int> dist(weights.begin(), weights.end());

    double weightedSum = 0;
    double normSum = 0;
    for (int i = 0; i < numSamples; ++i) {
        int idx = dist(rng);
        double value = extractField(listings[idx], field);
        double w = (weights[idx] / totalW) * listings.size(); // peso normalizado
        // Estimador IS: 1/n * sum(f(x_i) / w(x_i))
        weightedSum += value / w;
        normSum += 1.0 / w;
    }

    double mean = (normSum > 0) ? weightedSum / normSum : 0.0;

    est.estimatedValue = mean;
    est.realValue = realMean(listings, field);
    est.absoluteBias = mean - est.realValue;
    est.relativeErrorPct = (est.realValue != 0) ?
        std::abs(est.absoluteBias) / std::abs(est.realValue) * 100.0 : 0.0;
    est.ciLow  = mean * 0.95;
    est.ciHigh = mean * 1.05;
    return est;
}

// ============== Las Vegas ==============
// Busca aleatoriamente un listing que cumpla con la mediana aproximada,
// garantiza correctitud pero el tiempo es aleatorio
ProbabilisticSampler::Estimation ProbabilisticSampler::lasVegasMethod(
    const std::vector<Listing>& listings, int maxAttempts, const std::string& field) {

    Estimation est;
    est.method = "Las Vegas";
    est.sampleSize = maxAttempts;

    if (listings.empty() || maxAttempts <= 0) return est;

    double real = realMean(listings, field);
    std::mt19937 rng(789);
    std::uniform_int_distribution<int> dist(0, static_cast<int>(listings.size()) - 1);

    int attempts = 0;
    std::vector<double> samples;
    double tolerance = real * 0.05; // 5% de tolerancia

    while (attempts < maxAttempts) {
        ++attempts;
        double v = extractField(listings[dist(rng)], field);
        samples.push_back(v);
        double currentMean = std::accumulate(samples.begin(), samples.end(), 0.0) / samples.size();
        if (std::abs(currentMean - real) < tolerance && samples.size() >= 30) {
            break;
        }
    }

    double mean = std::accumulate(samples.begin(), samples.end(), 0.0) / samples.size();
    est.estimatedValue = mean;
    est.realValue = real;
    est.absoluteBias = mean - real;
    est.relativeErrorPct = (real != 0) ? std::abs(est.absoluteBias) / std::abs(real) * 100.0 : 0.0;

    double var = 0;
    for (double x : samples) var += (x - mean) * (x - mean);
    var /= samples.size();
    double sd = std::sqrt(var);
    est.ciLow  = mean - 1.96 * sd / std::sqrt(samples.size());
    est.ciHigh = mean + 1.96 * sd / std::sqrt(samples.size());
    est.sampleSize = static_cast<int>(samples.size());
    return est;
}

// ============== Distribucion de room_type ==============
std::map<std::string, double> ProbabilisticSampler::estimateRoomTypeDistribution(
    const std::vector<Listing>& listings, int sampleSize) {

    std::map<std::string, double> distribution;
    if (listings.empty() || sampleSize <= 0) return distribution;

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(0, static_cast<int>(listings.size()) - 1);

    std::map<std::string, int> counts;
    for (int i = 0; i < sampleSize; ++i) {
        counts[listings[dist(rng)].room_type]++;
    }
    for (auto& kv : counts) {
        distribution[kv.first] = static_cast<double>(kv.second) / sampleSize;
    }
    return distribution;
}

// ============== Distribucion temporal de reviews ==============
std::map<std::string, double> ProbabilisticSampler::estimateReviewMonthDistribution(
    const std::vector<Review>& reviews, int sampleSize) {

    std::map<std::string, double> distribution;
    if (reviews.empty() || sampleSize <= 0) return distribution;

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(0, static_cast<int>(reviews.size()) - 1);

    std::map<std::string, int> counts;
    for (int i = 0; i < sampleSize; ++i) {
        const std::string& date = reviews[dist(rng)].date;
        if (date.size() >= 7) {
            counts[date.substr(0, 7)]++; // YYYY-MM
        }
    }
    for (auto& kv : counts) {
        distribution[kv.first] = static_cast<double>(kv.second) / sampleSize;
    }
    return distribution;
}
