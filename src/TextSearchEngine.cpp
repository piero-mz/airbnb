#include "TextSearchEngine.h"
#include <algorithm>
#include <cctype>
#include <set>
using namespace std;

std::string TextSearchEngine::toLower(const std::string& s) {
    std::string r = s;
    std::transform(r.begin(), r.end(), r.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return r;
}

// ============== Fuerza Bruta ==============
std::vector<int> TextSearchEngine::bruteForce(const std::string& text, const std::string& pattern) {
    std::vector<int> positions;
    if (pattern.empty() || text.size() < pattern.size()) return positions;

    std::string T = toLower(text);
    std::string P = toLower(pattern);

    for (size_t i = 0; i <= T.size() - P.size(); ++i) {
        size_t j = 0;
        while (j < P.size() && T[i + j] == P[j]) ++j;
        if (j == P.size()) positions.push_back(static_cast<int>(i));
    }
    return positions;
}

// ============== KMP ==============
std::vector<int> TextSearchEngine::buildLPS(const std::string& pattern) {
    int n = static_cast<int>(pattern.size());
    std::vector<int> lps(n, 0);
    int len = 0, i = 1;
    while (i < n) {
        if (pattern[i] == pattern[len]) {
            lps[i++] = ++len;
        } else {
            if (len != 0) len = lps[len - 1];
            else          lps[i++] = 0;
        }
    }
    return lps;
}

std::vector<int> TextSearchEngine::kmp(const std::string& text, const std::string& pattern) {
    std::vector<int> positions;
    if (pattern.empty() || text.size() < pattern.size()) return positions;

    std::string T = toLower(text);
    std::string P = toLower(pattern);

    std::vector<int> lps = buildLPS(P);
    int i = 0, j = 0;
    int n = static_cast<int>(T.size()), m = static_cast<int>(P.size());

    while (i < n) {
        if (T[i] == P[j]) { ++i; ++j; }
        if (j == m) {
            positions.push_back(i - j);
            j = lps[j - 1];
        } else if (i < n && T[i] != P[j]) {
            if (j != 0) j = lps[j - 1];
            else        ++i;
        }
    }
    return positions;
}

// ============== Rabin-Karp ==============
std::vector<int> TextSearchEngine::rabinKarp(const std::string& text, const std::string& pattern) {
    std::vector<int> positions;
    if (pattern.empty() || text.size() < pattern.size()) return positions;

    std::string T = toLower(text);
    std::string P = toLower(pattern);

    const int d = 256;
    const long long q = 1000000007LL;
    int n = static_cast<int>(T.size()), m = static_cast<int>(P.size());
    long long h = 1, p = 0, t = 0;

    for (int i = 0; i < m - 1; ++i) h = (h * d) % q;
    for (int i = 0; i < m; ++i) {
        p = (d * p + P[i]) % q;
        t = (d * t + T[i]) % q;
    }

    for (int i = 0; i <= n - m; ++i) {
        if (p == t) {
            bool match = true;
            for (int j = 0; j < m; ++j) {
                if (T[i + j] != P[j]) { match = false; break; }
            }
            if (match) positions.push_back(i);
        }
        if (i < n - m) {
            t = (d * (t - T[i] * h) + T[i + m]) % q;
            if (t < 0) t += q;
        }
    }
    return positions;
}

// ============== Busquedas en colecciones ==============
std::vector<int> TextSearchEngine::searchInListings(const std::vector<Listing>& listings,
                                                     const std::string& pattern,
                                                     TextField field,
                                                     const std::string& algorithm) {
    std::vector<int> matched;
    for (size_t i = 0; i < listings.size(); ++i) {
        const std::string* text = nullptr;
        switch (field) {
            case TextField::NAME:        text = &listings[i].name; break;
            case TextField::DESCRIPTION: text = &listings[i].description; break;
            case TextField::AMENITIES:   text = &listings[i].amenities; break;
            default: continue;
        }

        std::vector<int> hits;
        if (algorithm == "KMP")      hits = kmp(*text, pattern);
        else if (algorithm == "RK")  hits = rabinKarp(*text, pattern);
        else                          hits = bruteForce(*text, pattern);

        if (!hits.empty()) matched.push_back(static_cast<int>(i));
    }
    return matched;
}

std::vector<int> TextSearchEngine::searchInReviews(const std::vector<Review>& reviews,
                                                    const std::string& pattern,
                                                    const std::string& algorithm) {
    std::vector<int> matched;
    for (size_t i = 0; i < reviews.size(); ++i) {
        std::vector<int> hits;
        if (algorithm == "KMP")      hits = kmp(reviews[i].comments, pattern);
        else if (algorithm == "RK")  hits = rabinKarp(reviews[i].comments, pattern);
        else                          hits = bruteForce(reviews[i].comments, pattern);

        if (!hits.empty()) matched.push_back(static_cast<int>(i));
    }
    return matched;
}

// ============== Precision / Recall / F1 ==============
TextSearchEngine::QualityMetrics TextSearchEngine::computeQuality(const std::vector<int>& retrieved,
                                                                    const std::vector<int>& relevant) {
    QualityMetrics m{0.0, 0.0, 0.0};
    std::set<int> relSet(relevant.begin(), relevant.end());
    std::set<int> retSet(retrieved.begin(), retrieved.end());

    int tp = 0;
    for (int x : retSet) if (relSet.count(x)) ++tp;
    int fp = static_cast<int>(retSet.size()) - tp;
    int fn = static_cast<int>(relSet.size()) - tp;

    if (tp + fp > 0) m.precision = static_cast<double>(tp) / (tp + fp);
    if (tp + fn > 0) m.recall    = static_cast<double>(tp) / (tp + fn);
    if (m.precision + m.recall > 0)
        m.f1 = 2.0 * m.precision * m.recall / (m.precision + m.recall);
    return m;
}
