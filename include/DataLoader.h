#ifndef DATALOADER_H
#define DATALOADER_H

#include <vector>
#include <string>
#include "Listing.h"
#include "Review.h"

enum class City {
    BUENOS_AIRES,
    LONDRES,
    PARIS,
    RIO_DE_JANEIRO
};

class DataLoader {
private:
    std::vector<Listing> listings;
    std::vector<Review> reviews;
    City currentCity;

    // Helpers
    std::vector<std::string> parseCSVLine(const std::string& line) const;
    double safeStod(const std::string& s, double def = 0.0) const;
    int safeStoi(const std::string& s, int def = 0) const;
    long long safeStoll(const std::string& s, long long def = 0) const;

public:
    DataLoader();

    // Carga desde archivos CSV reales
    bool loadListingsFromCSV(const std::string& filepath);
    bool loadListingsDetailedCSV(const std::string& filepath);
    bool loadReviewsFromCSV(const std::string& filepath);

    // Generador de datos simulados realistas por ciudad
    void generateSimulatedData(City city, int numListings, int numReviewsPerListing);

    // Getters
    const std::vector<Listing>& getListings() const { return listings; }
    const std::vector<Review>& getReviews() const { return reviews; }
    std::vector<Listing>& getListingsMutable() { return listings; }
    std::vector<Review>& getReviewsMutable() { return reviews; }

    City getCurrentCity() const { return currentCity; }
    std::string getCityName() const;

    // Info
    void printSummary() const;
    void clear();
};

#endif
