#include "ConsoleUI.h"
#include <iostream>
#include <limits>
#include <fstream>
using namespace std;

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
    cout << "\n========================================\n";
    cout << " SISTEMA DE ANALISIS AIRBNB - Avance 3\n";
    cout << "========================================\n";
    cout << " 1. Cargar dataset (elegir ciudad)\n";
    cout << " 2. Ejecutar Modulo M1 (Ordenamiento y Ranking)\n";
    cout << " 3. Ejecutar Modulo M2 (Busqueda Textual)\n";
    cout << " 4. Ejecutar Modulo M3 (Muestreo Probabilistico)\n";
    cout << " 5. Ejecutar Modulo M4 (Busqueda en Grafos)\n";
    cout << " 6. Ejecutar Modulo M5 (Busqueda por Rangos)\n";
    cout << " 7. Ejecutar Modulo M6 (Busqueda Heuristica)\n";
    cout << " 8. Ejecutar Modulo M7 (Busqueda Espacial)\n";
    cout << " 9. Ver resumen de metricas recolectadas\n";
    cout << "10. Exportar metricas (CSV / JSON)\n";
    cout << " 0. Salir\n";
    cout << "----------------------------------------\n";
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
    showCityMenu();
    int op = readInt("Opcion: ", 0, 4);
    if (op == 0) return;

    std::string folder;
    switch (op) {
        case 1: folder = "buenos_aires";   break;
        case 2: folder = "londres";        break;
        case 3: folder = "paris";          break;
        case 4: folder = "rio_de_janeiro"; break;
        default: return;
    }

    std::string base = "data/" + folder + "/";
    std::cout << "\nCargando datasets desde: " << base << "\n";

    bool okListings = loader.loadListingsFromCSV(base + "listings.csv");
    if (!okListings) {
        std::cout << "No se encontro " << base << "listings.csv\n";
        std::cout << "Coloque los archivos descargados de Inside Airbnb en esa carpeta.\n";
        return;
    }

    // Enriquecer con listings_detailed si existe (description, amenities, rating)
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

    // Calendar (opcional, carga hasta 1M filas para no saturar RAM)
    std::string calPath = base + "calendar.csv";
    std::ifstream testC(calPath);
    if (testC.good()) {
        testC.close();
        std::cout << "Cargando calendar (1M registros)...\n";
        loader.loadCalendarFromCSV(calPath, 1000000);
    }

    loader.printSummary();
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

void ConsoleUI::showM4Menu() const {
    std::cout << "\n--- Modulo M4: Busqueda en Grafos ---\n";
    std::cout << " 1. Grafo de proximidad: Dijkstra / Bellman-Ford / Floyd-Warshall\n";
    std::cout << " 2. Grafo de barrios: MST (Kruskal / Prim / Boruvka)\n";
    std::cout << " 3. DFS + Tarjan (puntos de articulacion)\n";
    std::cout << " 0. Volver\n";
}

void ConsoleUI::showM5Menu() const {
    std::cout << "\n--- Modulo M5: Busqueda por Rangos ---\n";
    std::cout << " 1. Rangos en listings (Segment Tree / Fenwick / AVL / BinSearch)\n";
    std::cout << " 2. Rangos en calendario con actualizaciones dinamicas\n";
    std::cout << " 0. Volver\n";
}

void ConsoleUI::runModuleM4() {
    if (loader.getListings().empty()) {
        std::cout << "Primero cargue un dataset.\n"; return;
    }
    showM4Menu();
    int op = readInt("Opcion: ", 0, 3);
    if (op == 0) return;
    if      (op == 1) manager.runProximityGraphBenchmark({500, 5000, 27000});
    else if (op == 2) manager.runNeighbourhoodGraphBenchmark();
    else if (op == 3) manager.runDFSTarjanBenchmark();
}

void ConsoleUI::runModuleM5() {
    if (loader.getListings().empty()) {
        std::cout << "Primero cargue un dataset.\n"; return;
    }
    showM5Menu();
    int op = readInt("Opcion: ", 0, 2);
    if (op == 0) return;

    if (op == 1) {
        std::cout << "\nCampo:\n 1.availability  2.reviews  3.minimum_nights  4.rating\n";
        int f = readInt("Opcion: ", 1, 4);
        std::string field;
        if (f == 1)      field = "availability";
        else if (f == 2) field = "reviews";
        else if (f == 3) field = "minimum_nights";
        else             field = "rating";
        int nQ = readInt("Numero de consultas (100-10000): ", 100, 10000);
        manager.runRangeBenchmark(field, nQ);
    } else if (op == 2) {
        if (loader.getCalendar().empty()) {
            std::cout << "Cargando calendar (puede tardar, 1M registros)...\n";
            loader.loadCalendarFromCSV("data/buenos_aires/calendar.csv", 1000000);
        }
        if (loader.getCalendar().empty()) {
            std::cout << "No se pudo cargar el calendario.\n"; return;
        }
        int nOps = readInt("Numero de operaciones mixtas (100-10000): ", 100, 10000);
        manager.runCalendarRangeBenchmark(nOps);
    }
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
        int op = readInt("Opcion: ", 0, 10);
        switch (op) {
            case 1: loadCityData();   break;
            case 2: runModuleM1();    break;
            case 3: runModuleM2();    break;
            case 4: runModuleM3();    break;
            case 5: runModuleM4();    break;
            case 6: runModuleM5();    break;
            case 7: runModuleM6();    break;
            case 8: runModuleM7();    break;
            case 9: showMetrics();    break;
            case 10: exportResults();  break;
            case 0:
                std::cout << "\nFin del programa. Hasta luego.\n";
                return;
        }
    }
}

void ConsoleUI::showM6Menu() const {
    cout << "\n--- Modulo M6: Busqueda Heuristica ---\n";
    cout << " 1. Knapsack: Greedy / DP / Backtracking / Branch&Bound\n";
    cout << " 2. Set Cover: barrios que cubren todos los room_types\n";
    cout << " 3. Vertex Cover: cubrimiento minimo del grafo de barrios\n";
    cout << " 0. Volver\n";
}

void ConsoleUI::showM7Menu() const {
    cout << "\n--- Modulo M7: Busqueda Espacial ---\n";
    cout << " 1. KD-Tree + KNN (K vecinos mas cercanos)\n";
    cout << " 2. Busqueda por radio (range search)\n";
    cout << " 3. Convex Hull de barrios (Graham Scan)\n";
    cout << " 0. Volver\n";
}

void ConsoleUI::runModuleM6() {
    if (loader.getListings().empty()) { cout << "Primero cargue un dataset.\n"; return; }
    showM6Menu();
    int op = readInt("Opcion: ", 0, 3);
    if (op == 0) return;
    if (op == 1) {
        cout << "\nCampo de peso:\n 1. minimum_nights\n 2. price\n";
        string wf = readInt("Opcion: ", 1, 2) == 1 ? "minimum_nights" : "price";
        cout << "\nCampo de valor:\n 1. rating\n 2. number_of_reviews\n";
        string vf = readInt("Opcion: ", 1, 2) == 1 ? "rating" : "reviews";
        int cap = readInt("Capacidad (ej. 30 noches, 500 precio): ", 1, 9999);
        manager.runKnapsackBenchmark(wf, vf, cap, {20, 100, 500, 1000});
    } else if (op == 2) {
        manager.runSetCoverBenchmark();
    } else if (op == 3) {
        manager.runVertexCoverBenchmark();
    }
}

void ConsoleUI::runModuleM7() {
    if (loader.getListings().empty()) { cout << "Primero cargue un dataset.\n"; return; }
    showM7Menu();
    int op = readInt("Opcion: ", 0, 3);
    if (op == 0) return;
    if      (op == 1) manager.runKDTreeBenchmark({1, 5, 10, 50});
    else if (op == 2) manager.runRangeSearchBenchmark({0.5, 1.0, 2.0, 5.0, 10.0});
    else if (op == 3) manager.runConvexHullBenchmark();
}
