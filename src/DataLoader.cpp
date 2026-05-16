#include "DataLoader.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <random>
#include <algorithm>
#include <unordered_map>
#include <cctype>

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

void DataLoader::generateSimulatedData(City city, int numListings, int numReviewsPerListing) {
    currentCity = city;
    listings.clear();
    reviews.clear();

    // Parametros realistas segun ciudad
    std::vector<std::string> barrios;
    std::vector<std::string> nombres_base;
    std::vector<std::string> palabras_descripcion;
    double price_min = 0.0, price_max = 100.0, lat_base = 0.0, lon_base = 0.0;

    switch (city) {
        case City::BUENOS_AIRES:
            barrios = {"Palermo", "Recoleta", "San Telmo", "Belgrano", "Almagro",
                       "Caballito", "Puerto Madero", "Villa Crespo", "Nuñez", "Colegiales"};
            nombres_base = {"Hermoso depto", "Acogedor loft", "Casa en", "Suite en",
                            "Apartamento moderno en", "Estudio en"};
            palabras_descripcion = {"piscina", "wifi", "centrico", "luminoso", "tranquilo",
                                    "moderno", "amplio", "comodo", "elegante", "renovado"};
            price_min = 20.0; price_max = 250.0;
            lat_base = -34.61; lon_base = -58.40;
            break;
        case City::LONDRES:
            barrios = {"Westminster", "Camden", "Kensington", "Hackney", "Islington",
                       "Lambeth", "Southwark", "Tower Hamlets", "Wandsworth", "Chelsea"};
            nombres_base = {"Lovely flat in", "Cozy studio in", "Modern apartment in",
                            "Spacious house in", "Stylish loft in", "Charming room in"};
            palabras_descripcion = {"pool", "wifi", "central", "bright", "quiet",
                                    "modern", "spacious", "comfortable", "elegant", "renovated"};
            price_min = 50.0; price_max = 500.0;
            lat_base = 51.51; lon_base = -0.13;
            break;
        case City::PARIS:
            barrios = {"Le Marais", "Montmartre", "Saint-Germain", "Bastille",
                       "Latin Quarter", "Champs-Elysees", "Belleville", "Pigalle",
                       "Montparnasse", "Opera"};
            nombres_base = {"Charmant appartement", "Studio cosy", "Loft moderne",
                            "Belle maison", "Suite elegante", "Chambre lumineuse"};
            palabras_descripcion = {"piscine", "wifi", "central", "lumineux", "calme",
                                    "moderne", "spacieux", "confortable", "elegant", "renove"};
            price_min = 60.0; price_max = 450.0;
            lat_base = 48.85; lon_base = 2.35;
            break;
        case City::RIO_DE_JANEIRO:
            barrios = {"Copacabana", "Ipanema", "Leblon", "Botafogo", "Centro",
                       "Santa Teresa", "Lapa", "Barra da Tijuca", "Flamengo", "Tijuca"};
            nombres_base = {"Apartamento na", "Studio na", "Casa em", "Suite na",
                            "Cobertura em", "Quarto em"};
            palabras_descripcion = {"piscina", "wifi", "central", "luminoso", "tranquilo",
                                    "moderno", "amplo", "confortavel", "elegante", "praia"};
            price_min = 30.0; price_max = 300.0;
            lat_base = -22.97; lon_base = -43.18;
            break;
    }

    std::vector<std::string> room_types = {"Entire home/apt", "Private room", "Shared room", "Hotel room"};
    std::vector<double> room_type_probs = {0.55, 0.40, 0.03, 0.02};

    std::vector<std::string> comments_pool = {
        "Great place to stay, very clean and comfortable. Highly recommended!",
        "El anfitrion fue muy amable, ubicacion perfecta y centrica.",
        "Lugar tranquilo con buena iluminacion y wifi rapido.",
        "Beautiful apartment, would definitely stay again. Pool was amazing.",
        "Excelente relacion calidad precio, muy renovado y moderno.",
        "Cozy and central, perfect for a weekend trip. Loved the amenities.",
        "Magnifique appartement, tres bien situe et calme.",
        "Otimo lugar, muito proximo da praia e do centro.",
        "The host was very helpful, the place was spotless and elegant.",
        "Spacious and bright, with all the comforts you could need."
    };

    std::mt19937 rng(42 + static_cast<int>(city));
    std::uniform_real_distribution<double> price_dist(price_min, price_max);
    std::uniform_int_distribution<int> reviews_dist(0, 500);
    std::uniform_real_distribution<double> rating_dist(3.0, 5.0);
    std::uniform_int_distribution<int> availability_dist(0, 365);
    std::uniform_int_distribution<int> min_nights_dist(1, 30);
    std::uniform_int_distribution<int> barrio_dist(0, barrios.size() - 1);
    std::uniform_int_distribution<int> nombre_dist(0, nombres_base.size() - 1);
    std::uniform_int_distribution<int> desc_dist(0, palabras_descripcion.size() - 1);
    std::uniform_real_distribution<double> room_prob_dist(0.0, 1.0);
    std::uniform_real_distribution<double> coord_jitter(-0.05, 0.05);
    std::uniform_int_distribution<int> comment_dist(0, comments_pool.size() - 1);

    auto pickRoomType = [&]() {
        double r = room_prob_dist(rng);
        double acc = 0.0;
        for (size_t i = 0; i < room_types.size(); ++i) {
            acc += room_type_probs[i];
            if (r <= acc) return room_types[i];
        }
        return room_types[0];
    };

    // Generar listings
    for (int i = 0; i < numListings; ++i) {
        Listing l;
        l.id = 1000000 + i;
        l.host_id = 500000 + (i % (numListings / 3 + 1));
        l.host_name = "Host_" + std::to_string(l.host_id);
        l.neighbourhood = barrios[barrio_dist(rng)];
        l.name = nombres_base[nombre_dist(rng)] + " " + l.neighbourhood;
        l.latitude = lat_base + coord_jitter(rng);
        l.longitude = lon_base + coord_jitter(rng);
        l.room_type = pickRoomType();
        l.price = price_dist(rng);
        l.minimum_nights = min_nights_dist(rng);
        l.number_of_reviews = reviews_dist(rng);
        l.review_scores_rating = rating_dist(rng);
        l.availability_365 = availability_dist(rng);

        // Descripcion con 5 palabras aleatorias
        std::string desc;
        for (int k = 0; k < 5; ++k) {
            desc += palabras_descripcion[desc_dist(rng)] + " ";
        }
        l.description = desc;
        l.amenities = palabras_descripcion[desc_dist(rng)] + "," +
                      palabras_descripcion[desc_dist(rng)] + "," +
                      palabras_descripcion[desc_dist(rng)];

        listings.push_back(l);
    }

    // Generar reviews
    long long reviewId = 1;
    for (const auto& l : listings) {
        int nRev = std::min(numReviewsPerListing, l.number_of_reviews);
        for (int j = 0; j < nRev; ++j) {
            Review r;
            r.listing_id = l.id;
            r.id = reviewId++;
            r.date = "2024-" + std::to_string(1 + (j % 12)) + "-15";
            r.reviewer_id = 700000 + j;
            r.reviewer_name = "User_" + std::to_string(r.reviewer_id);
            r.comments = comments_pool[comment_dist(rng)];
            reviews.push_back(r);
        }
    }

    std::cout << "[SIMULACION] Ciudad: " << getCityName()
              << " | Listings: " << listings.size()
              << " | Reviews: " << reviews.size() << "\n";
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
}
