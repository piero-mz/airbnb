#ifndef TEXT_SEARCH_ENGINE_H
#define TEXT_SEARCH_ENGINE_H

#include <string>
#include <vector>
#include "Listing.h"
#include "Review.h"

enum class TextField {
    NAME,
    DESCRIPTION,
    AMENITIES,
    COMMENTS
};

class TextSearchEngine {
private:
    // Helpers
    static std::string toLower(const std::string& s);
    static std::vector<int> buildLPS(const std::string& pattern);

public:
    // --- Algoritmos de busqueda de patrones (devuelven posiciones donde aparece el patron) ---
    static std::vector<int> bruteForce(const std::string& text, const std::string& pattern);
    static std::vector<int> kmp(const std::string& text, const std::string& pattern);
    static std::vector<int> rabinKarp(const std::string& text, const std::string& pattern);

    // --- Busqueda en colecciones ---
    static std::vector<int> searchInListings(const std::vector<Listing>& listings,
                                              const std::string& pattern,
                                              TextField field,
                                              const std::string& algorithm); // "BF", "KMP", "RK"

    static std::vector<int> searchInReviews(const std::vector<Review>& reviews,
                                             const std::string& pattern,
                                             const std::string& algorithm);

    // --- Metricas de calidad ---
    struct QualityMetrics {
        double precision;
        double recall;
        double f1;
    };

    static QualityMetrics computeQuality(const std::vector<int>& retrieved,
                                          const std::vector<int>& relevant);
};

#endif
