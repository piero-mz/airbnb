#include "ConsoleUI.h"
#include <iostream>
#include <limits>
#include <fstream>

ConsoleUI::ConsoleUI(DataLoader& dl, QueryManager& qm, MetricsCollector& mc)
    : loader(dl), manager(qm), metrics(mc) {}

int ConsoleUI::readInt(const std::string& prompt, int minVal, int maxVal) {
    int val;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val && val >= minVal && val <= maxVal) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        }
        std::cout << "  Entrada invalida. Debe estar entre " << minVal
                  << " y " << maxVal << ".\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

std::string ConsoleUI::readString(const std::string& prompt) {
    std::string s;
    std::cout << prompt;
    std::getline(std::cin, s);
    return s;
}

void ConsoleUI::showMainMenu() const {
    std::cout << "\n========================================\n";
    std::cout << " SISTEMA DE ANALISIS AIRBNB - Avance 1\n";
    std::cout << "========================================\n";
    std::cout << " 1. Cargar / generar dataset (elegir ciudad)\n";
    std::cout << " 2. Ejecutar Modulo M1 (Ordenamiento y Ranking)\n";
    std::cout << " 3. Ejecutar Modulo M2 (Busqueda Textual)\n";
    std::cout << " 4. Ejecutar Modulo M3 (Muestreo Probabilistico)\n";
    std::cout << " 5. Ver resumen de metricas recolectadas\n";
    std::cout << " 6. Exportar metricas (CSV / JSON)\n";
    std::cout << " 0. Salir\n";
    std::cout << "----------------------------------------\n";
}

void ConsoleUI::showCityMenu() const {
    std::cout << "\n--- Seleccionar ciudad ---\n";
    std::cout << " 1. Buenos Aires (~27,000 listings)\n";
    std::cout << " 2. Londres (~95,000 listings)\n";
    std::cout << " 3. Paris (~82,000 listings)\n";
    std::cout << " 4. Rio de Janeiro (~43,000 listings)\n";
    std::cout << " 0. Cancelar\n";
}

void ConsoleUI::showM1Menu() const {
    std::cout << "\n--- Modulo M1: Ordenamiento y Ranking ---\n";
    std::cout << " 1. Benchmark de ordenamientos (5 algoritmos)\n";
    std::cout << " 2. Benchmark de busqueda binaria\n";
    std::cout << " 0. Volver\n";
}

void ConsoleUI::showM2Menu() const {
    std::cout << "\n--- Modulo M2: Busqueda Textual ---\n";
    std::cout << " 1. Buscar patron en nombres de listings\n";
    std::cout << " 2. Buscar patron en descripciones\n";
    std::cout << " 3. Buscar patron en comentarios de reviews\n";
    std::cout << " 4. Benchmark de tablas hash (3 variantes x 3 factores carga)\n";
    std::cout << " 0. Volver\n";
}

void ConsoleUI::showM3Menu() const {
    std::cout << "\n--- Modulo M3: Muestreo Probabilistico ---\n";
    std::cout << " 1. Muestreo (Simple / Estratificado / Reservoir)\n";
    std::cout << " 2. Monte Carlo (Clasico / Importancia / Las Vegas)\n";
    std::cout << " 3. Estimar distribucion de room_type\n";
    std::cout << " 0. Volver\n";
}

void ConsoleUI::loadCityData() {
    std::cout << "\n--- Tipo de datos ---\n";
    std::cout << " 1. Datos REALES desde CSV (carpeta data/)\n";
    std::cout << " 2. Datos SIMULADOS (generador interno)\n";
    std::cout << " 0. Cancelar\n";
    int tipo = readInt("Opcion: ", 0, 2);
    if (tipo == 0) return;

    showCityMenu();
    int op = readInt("Opcion: ", 0, 4);
    if (op == 0) return;

    City city;
    std::string folder;
    int nListings = 1000;
    switch (op) {
        case 1: city = City::BUENOS_AIRES;   folder = "buenos_aires";    nListings = 27000; break;
        case 2: city = City::LONDRES;        folder = "londres";         nListings = 50000; break;
        case 3: city = City::PARIS;          folder = "paris";           nListings = 50000; break;
        case 4: city = City::RIO_DE_JANEIRO; folder = "rio_de_janeiro";  nListings = 43000; break;
        default: return;
    }

    if (tipo == 1) {
        // Datos reales
        std::string base = "data/" + folder + "/";
        std::cout << "\nCargando datasets reales desde: " << base << "\n";

        bool okListings = loader.loadListingsFromCSV(base + "listings.csv");
        if (!okListings) {
            std::cout << "No se encontro " << base << "listings.csv\n";
            std::cout << "Coloque los archivos descargados de Inside Airbnb en esa carpeta.\n";
            return;
        }

        // Intentar cargar el detallado para enriquecer (description, amenities, rating)
        std::string detailed = base + "listings_detailed.csv";
        std::ifstream test(detailed);
        if (test.good()) {
            test.close();
            std::cout << "Enriqueciendo con listings_detailed.csv...\n";
            loader.loadListingsDetailedCSV(detailed);
        }

        // Reviews
        std::string reviewsPath = base + "reviews.csv";
        std::ifstream testR(reviewsPath);
        if (testR.good()) {
            testR.close();
            std::cout << "Cargando reviews (esto puede tardar)...\n";
            loader.loadReviewsFromCSV(reviewsPath);
        } else {
            std::cout << "No se encontro reviews.csv (se continua sin reviews).\n";
        }

        loader.printSummary();
    } else {
        // Datos simulados
        std::cout << "\nGenerando datos simulados...\n";
        int nRevPerListing = 3;
        loader.generateSimulatedData(city, nListings, nRevPerListing);
        loader.printSummary();
    }
}

void ConsoleUI::runModuleM1() {
    if (loader.getListings().empty()) {
        std::cout << "Primero cargue un dataset (opcion 1 del menu principal).\n";
        return;
    }

    showM1Menu();
    int op = readInt("Opcion: ", 0, 2);
    if (op == 0) return;

    SortField field = SortField::PRICE;
    std::cout << "\nCampo a ordenar:\n";
    std::cout << " 1. price\n 2. rating\n 3. number_of_reviews\n 4. availability_365\n 5. minimum_nights\n";
    int f = readInt("Opcion: ", 1, 5);
    switch (f) {
        case 1: field = SortField::PRICE; break;
        case 2: field = SortField::RATING; break;
        case 3: field = SortField::NUMBER_OF_REVIEWS; break;
        case 4: field = SortField::AVAILABILITY; break;
        case 5: field = SortField::MINIMUM_NIGHTS; break;
    }

    if (op == 1) {
        manager.runSortingBenchmark(field, {1000, 10000, 50000, 100000});
    } else {
        int q = readInt("Cantidad de consultas: ", 100, 1000000);
        manager.runBinarySearchBenchmark(field, q);
    }
}

void ConsoleUI::runModuleM2() {
    if (loader.getListings().empty()) {
        std::cout << "Primero cargue un dataset.\n";
        return;
    }

    showM2Menu();
    int op = readInt("Opcion: ", 0, 4);
    if (op == 0) return;

    if (op >= 1 && op <= 3) {
        std::string pattern = readString("Ingrese el patron a buscar: ");
        if (pattern.empty()) { std::cout << "Patron vacio.\n"; return; }
        TextField field = TextField::NAME;
        if (op == 2) field = TextField::DESCRIPTION;
        if (op == 3) {
            manager.runReviewSearchBenchmark(pattern);
            return;
        }
        manager.runTextSearchBenchmark(pattern, field);
    } else if (op == 4) {
        manager.runHashIndexBenchmark({0.5, 0.75, 0.9});
    }
}

void ConsoleUI::runModuleM3() {
    if (loader.getListings().empty()) {
        std::cout << "Primero cargue un dataset.\n";
        return;
    }

    showM3Menu();
    int op = readInt("Opcion: ", 0, 3);
    if (op == 0) return;

    std::string field = "price";
    if (op != 3) {
        std::cout << "\nCampo a estimar:\n 1. price\n 2. rating\n";
        int f = readInt("Opcion: ", 1, 2);
        field = (f == 1) ? "price" : "rating";
    }

    if (op == 1) {
        manager.runSamplingBenchmark(field, {500, 1000, 5000});
    } else if (op == 2) {
        manager.runMonteCarloBenchmark(field, {1000, 5000, 10000, 50000});
    } else if (op == 3) {
        int n = readInt("Tamano de muestra: ", 100, 100000);
        auto dist = ProbabilisticSampler::estimateRoomTypeDistribution(
            loader.getListings(), n);
        std::cout << "\nDistribucion estimada de room_type (muestra de " << n << "):\n";
        for (auto& kv : dist) {
            std::cout << "  " << kv.first << ": " << kv.second * 100 << "%\n";
        }
    }
}

void ConsoleUI::showMetrics() {
    metrics.printAll();
}

void ConsoleUI::exportResults() {
    std::cout << "\n--- Exportar metricas ---\n";
    std::cout << " 1. CSV\n 2. JSON\n 3. Ambos\n 0. Cancelar\n";
    int op = readInt("Opcion: ", 0, 3);
    if (op == 0) return;
    if (op == 1 || op == 3) metrics.exportToCSV("results/metricas.csv");
    if (op == 2 || op == 3) metrics.exportToJSON("results/metricas.json");
}

void ConsoleUI::run() {
    while (true) {
        showMainMenu();
        int op = readInt("Opcion: ", 0, 6);
        switch (op) {
            case 1: loadCityData(); break;
            case 2: runModuleM1();  break;
            case 3: runModuleM2();  break;
            case 4: runModuleM3();  break;
            case 5: showMetrics();  break;
            case 6: exportResults(); break;
            case 0:
                std::cout << "\nFin del programa. Hasta luego.\n";
                return;
        }
    }
}
