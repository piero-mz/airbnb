#include "DataLoader.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <unordered_map>
#include <cctype>
using namespace std;

DataLoader::DataLoader() : currentCity(City::BUENOS_AIRES) {}

double DataLoader::safeStod(const std::string& s, double def) const {
    if (s.empty()) return def;
    try { return std::stod(s); } catch (...) { return def; }
}

int DataLoader::safeStoi(const std::string& s, int def) const {
    if (s.empty()) return def;
    try { return std::stoi(s); } catch (...) { return def; }
}

long long DataLoader::safeStoll(const std::string& s, long long def) const {
    if (s.empty()) return def;
    try { return std::stoll(s); } catch (...) { return def; }
}

// Parser CSV que respeta comillas dobles y comas internas
std::vector<std::string> DataLoader::parseCSVLine(const std::string& line) const {
    std::vector<std::string> fields;
    std::string field;
    bool insideQuotes = false;

    for (size_t i = 0; i < line.length(); ++i) {
        char c = line[i];
        if (c == '"') {
            if (insideQuotes && i + 1 < line.length() && line[i + 1] == '"') {
                field += '"';
                ++i;
            } else {
                insideQuotes = !insideQuotes;
            }
        } else if (c == ',' && !insideQuotes) {
            fields.push_back(field);
            field.clear();
        } else {
            field += c;
        }
    }
    fields.push_back(field);
    return fields;
}

bool DataLoader::loadListingsFromCSV(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: No se pudo abrir " << filepath << "\n";
        return false;
    }

    // Detectar ciudad por nombre de ruta
    if (filepath.find("buenos_aires") != std::string::npos)        currentCity = City::BUENOS_AIRES;
    else if (filepath.find("londres") != std::string::npos)        currentCity = City::LONDRES;
    else if (filepath.find("paris") != std::string::npos)          currentCity = City::PARIS;
    else if (filepath.find("rio") != std::string::npos)            currentCity = City::RIO_DE_JANEIRO;

    listings.clear();
    std::string line;
    bool isHeader = true;
    int loaded = 0;
    int skipped = 0;

    // Acumular lineas hasta cerrar comillas (manejo de campos multilinea)
    std::string buffer;

    while (std::getline(file, line)) {
        if (isHeader) { isHeader = false; continue; }
        if (line.empty() && buffer.empty()) continue;

        if (!buffer.empty()) buffer += "\n";
        buffer += line;

        // Contar comillas: si es impar, la fila esta incompleta (campo multilinea)
        int quoteCount = 0;
        for (char c : buffer) if (c == '"') ++quoteCount;
        if (quoteCount % 2 != 0) continue;

        auto fields = parseCSVLine(buffer);
        buffer.clear();

        // Estructura real de listings.csv de Inside Airbnb (19 columnas):
        // 0:id, 1:name, 2:host_id, 3:host_profile_id, 4:host_name,
        // 5:neighbourhood_group, 6:neighbourhood, 7:latitude, 8:longitude,
        // 9:room_type, 10:price, 11:minimum_nights, 12:number_of_reviews,
        // 13:last_review, 14:reviews_per_month, 15:calculated_host_listings_count,
        // 16:availability_365, 17:number_of_reviews_ltm, 18:license
        if (fields.size() < 17) { ++skipped; continue; }

        Listing l;
        l.id               = safeStoll(fields[0]);
        l.name             = fields[1];
        l.host_id          = safeStoll(fields[2]);
        l.host_name        = fields[4];
        l.neighbourhood    = fields[6];
        l.latitude         = safeStod(fields[7]);
        l.longitude        = safeStod(fields[8]);
        l.room_type        = fields[9];
        l.price            = safeStod(fields[10]);
        l.minimum_nights   = safeStoi(fields[11]);
        l.number_of_reviews= safeStoi(fields[12]);
        l.availability_365 = safeStoi(fields[16]);
        l.review_scores_rating = 0.0; // Esta columna esta en el listings detallado

        listings.push_back(l);
        ++loaded;
    }

    file.close();
    std::cout << "Listings cargados: " << loaded;
    if (skipped > 0) std::cout << " (" << skipped << " filas omitidas por formato)";
    std::cout << "\n";
    return true;
}

bool DataLoader::loadListingsDetailedCSV(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: No se pudo abrir " << filepath << "\n";
        return false;
    }

    // El detallado tiene 85 columnas, lo usamos para enriquecer description, amenities y rating
    // Estructura clave (basada en columnas reales de Inside Airbnb):
    // 0:id, 5:name, 6:description, 9:host_id, 33:neighbourhood, 36:latitude,
    // 37:longitude, 39:room_type, 45:amenities, 46:price, 47:minimum_nights,
    // 60:availability_365, 62:number_of_reviews, 71:review_scores_rating
    //
    // Indexamos los existentes por id para hacer un merge rapido
    std::unordered_map<long long, int> idToIndex;
    for (size_t i = 0; i < listings.size(); ++i) {
        idToIndex[listings[i].id] = static_cast<int>(i);
    }

    std::string line;
    bool isHeader = true;
    int enriched = 0;
    int newListings = 0;
    std::string buffer;

    while (std::getline(file, line)) {
        if (isHeader) { isHeader = false; continue; }
        if (line.empty() && buffer.empty()) continue;

        if (!buffer.empty()) buffer += "\n";
        buffer += line;

        int quoteCount = 0;
        for (char c : buffer) if (c == '"') ++quoteCount;
        if (quoteCount % 2 != 0) continue;

        auto f = parseCSVLine(buffer);
        buffer.clear();

        if (f.size() < 72) continue;

        long long id = safeStoll(f[0]);
        double rating = safeStod(f[71]);
        double priceDetailed = 0.0;
        if (f.size() > 46) {
            // El precio puede venir como "$45.00" — quitar dolares y comas
            std::string priceStr = f[46];
            std::string clean;
            for (char c : priceStr) {
                if (std::isdigit(c) || c == '.' || c == '-') clean += c;
            }
            priceDetailed = safeStod(clean);
        }

        auto it = idToIndex.find(id);
        if (it != idToIndex.end()) {
            // Enriquecer registro existente con description, amenities, rating y precio
            listings[it->second].description = (f.size() > 6) ? f[6] : "";
            listings[it->second].amenities   = (f.size() > 45) ? f[45] : "";
            if (rating > 0)         listings[it->second].review_scores_rating = rating;
            if (priceDetailed > 0)  listings[it->second].price = priceDetailed;
            ++enriched;
        }
    }

    file.close();
    std::cout << "Listings enriquecidos con datos detallados: " << enriched << "\n";
    if (newListings > 0) std::cout << "Nuevos listings agregados: " << newListings << "\n";
    return true;
}

bool DataLoader::loadReviewsFromCSV(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: No se pudo abrir " << filepath << "\n";
        return false;
    }

    reviews.clear();
    std::string line;
    bool isHeader = true;
    int loaded = 0;
    int skipped = 0;
    std::string buffer;

    while (std::getline(file, line)) {
        if (isHeader) { isHeader = false; continue; }
        if (line.empty() && buffer.empty()) continue;

        if (!buffer.empty()) buffer += "\n";
        buffer += line;

        // Si quedan comillas abiertas, este comentario es multilinea
        int quoteCount = 0;
        for (char c : buffer) if (c == '"') ++quoteCount;
        if (quoteCount % 2 != 0) continue;

        auto fields = parseCSVLine(buffer);
        buffer.clear();

        if (fields.size() < 2) { ++skipped; continue; }

        Review r;
        r.listing_id = safeStoll(fields[0]);
        if (fields.size() >= 2) r.id = safeStoll(fields[1]);
        if (fields.size() >= 3) r.date = fields[2];
        if (fields.size() >= 4) r.reviewer_id = safeStoll(fields[3]);
        if (fields.size() >= 5) r.reviewer_name = fields[4];
        if (fields.size() >= 6) r.comments = fields[5];

        reviews.push_back(r);
        ++loaded;
    }

    file.close();
    std::cout << "Reviews cargadas: " << loaded;
    if (skipped > 0) std::cout << " (" << skipped << " omitidas)";
    std::cout << "\n";
    return true;
}

std::string DataLoader::getCityName() const {
    switch (currentCity) {
        case City::BUENOS_AIRES: return "Buenos Aires";
        case City::LONDRES:      return "Londres";
        case City::PARIS:        return "Paris";
        case City::RIO_DE_JANEIRO: return "Rio de Janeiro";
    }
    return "Desconocida";
}

void DataLoader::printSummary() const {
    std::cout << "\n=== Resumen del dataset ===\n";
    std::cout << "Ciudad: " << getCityName() << "\n";
    std::cout << "Total listings: " << listings.size() << "\n";
    std::cout << "Total reviews:  " << reviews.size() << "\n";
    if (!listings.empty()) {
        double avgPrice = 0, avgRating = 0;
        int countPrice = 0, countRating = 0;
        for (const auto& l : listings) {
            if (l.price > 0) { avgPrice += l.price; ++countPrice; }
            if (l.review_scores_rating > 0) { avgRating += l.review_scores_rating; ++countRating; }
        }
        if (countPrice > 0) {
            avgPrice /= countPrice;
            std::cout << "Precio promedio: $" << avgPrice
                      << " (sobre " << countPrice << " listings con precio)\n";
        } else {
            std::cout << "Precio promedio: no disponible (este dataset no incluye precios)\n";
        }
        if (countRating > 0) {
            avgRating /= countRating;
            std::cout << "Rating promedio: " << avgRating
                      << " (sobre " << countRating << " listings con rating)\n";
        }
    }
    std::cout << "===========================\n\n";
}

void DataLoader::clear() {
    listings.clear();
    reviews.clear();
    calendar.clear();
}

bool DataLoader::loadCalendarFromCSV(const std::string& filepath, int maxRows) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: No se pudo abrir " << filepath << "\n";
        return false;
    }

    calendar.clear();
    std::string line;
    bool isHeader = true;
    int loaded = 0, skipped = 0;

    // listing_id,date,available,price,adjusted_price,minimum_nights,maximum_nights
    while (std::getline(file, line)) {
        if (isHeader) { isHeader = false; continue; }
        if (line.empty()) continue;
        if (maxRows > 0 && loaded >= maxRows) break;

        auto fields = parseCSVLine(line);
        if (fields.size() < 4) { ++skipped; continue; }

        CalendarEntry e;
        e.listing_id     = safeStoll(fields[0]);
        e.date           = fields[1];
        e.available      = (fields[2] == "t" || fields[2] == "true" || fields[2] == "1");
        // precio: puede venir como "$45.00" o vacío
        std::string priceStr = (fields.size() > 3) ? fields[3] : "";
        std::string pclean;
        for (char c : priceStr)
            if (std::isdigit(c) || c == '.' || c == '-') pclean += c;
        e.price          = safeStod(pclean);
        e.adjusted_price = (fields.size() > 4) ? safeStod(fields[4]) : 0.0;
        e.minimum_nights = (fields.size() > 5) ? safeStoi(fields[5]) : 0;
        e.maximum_nights = (fields.size() > 6) ? safeStoi(fields[6]) : 0;

        calendar.push_back(e);
        ++loaded;
    }

    file.close();
    std::cout << "Calendar cargado: " << loaded << " registros";
    if (skipped > 0) std::cout << " (" << skipped << " omitidos)";
    std::cout << "\n";
    return true;
}
