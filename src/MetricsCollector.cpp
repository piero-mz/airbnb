#include "MetricsCollector.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cmath>
using namespace std;
using namespace std::chrono;

MetricsCollector::MetricsCollector() : timerRunning(false) {}

void MetricsCollector::startTimer() {
    startTime = std::chrono::high_resolution_clock::now();
    timerRunning = true;
}

double MetricsCollector::stopTimer() {
    if (!timerRunning) return 0.0;
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - startTime);
    timerRunning = false;
    return duration.count() / 1000.0; // ms
}

void MetricsCollector::addRecord(const MetricRecord& r) {
    records.push_back(r);
}

void MetricsCollector::printAll() const {
    std::cout << "\n========== METRICAS RECOLECTADAS ==========\n";
    std::cout << std::left
              << std::setw(6)  << "Mod"
              << std::setw(22) << "Algoritmo"
              << std::setw(10) << "Tamano"
              << std::setw(12) << "Tiempo(ms)"
              << std::setw(15) << "Throughput"
              << std::setw(12) << "Memoria(MB)"
              << "Notas\n";
    std::cout << std::string(100, '-') << "\n";

    for (const auto& r : records) {
        std::cout << std::left
                  << std::setw(6)  << r.module
                  << std::setw(22) << r.algorithm
                  << std::setw(10) << r.inputSize
                  << std::setw(12) << std::fixed << std::setprecision(3) << r.timeMs
                  << std::setw(15) << std::fixed << std::setprecision(0) << r.throughput
                  << std::setw(12) << std::fixed << std::setprecision(2) << r.memoryMB
                  << r.notes << "\n";
    }
    std::cout << std::string(100, '-') << "\n\n";
}

void MetricsCollector::printByModule(const std::string& module) const {
    std::cout << "\n=== Metricas del modulo " << module << " ===\n";
    for (const auto& r : records) {
        if (r.module == module) {
            std::cout << r.algorithm
                      << " | n=" << r.inputSize
                      << " | tiempo=" << r.timeMs << " ms"
                      << " | throughput=" << r.throughput << " ops/s";
            if (r.precision > 0)     std::cout << " | precision=" << r.precision * 100 << "%";
            if (r.recall > 0)        std::cout << " | recall=" << r.recall * 100 << "%";
            if (r.f1Score > 0)       std::cout << " | F1=" << r.f1Score * 100 << "%";
            if (r.collisionRate > 0) std::cout << " | colisiones=" << r.collisionRate * 100 << "%";
            if (r.relativeError > 0) std::cout << " | error=" << r.relativeError << "%";
            std::cout << "\n";
        }
    }
    std::cout << "\n";
}

bool MetricsCollector::exportToCSV(const std::string& filepath) const {
    std::ofstream file(filepath);
    if (!file.is_open()) return false;

    file << "module,algorithm,inputSize,timeMs,throughput,memoryMB,"
         << "precision,recall,f1Score,collisionRate,bias,relativeError,notes\n";

    for (const auto& r : records) {
        file << r.module << "," << r.algorithm << "," << r.inputSize << ","
             << r.timeMs << "," << r.throughput << "," << r.memoryMB << ","
             << r.precision << "," << r.recall << "," << r.f1Score << ","
             << r.collisionRate << "," << r.bias << "," << r.relativeError << ","
             << "\"" << r.notes << "\"\n";
    }

    file.close();
    std::cout << "Metricas exportadas a: " << filepath << "\n";
    return true;
}

bool MetricsCollector::exportToJSON(const std::string& filepath) const {
    std::ofstream file(filepath);
    if (!file.is_open()) return false;

    file << "[\n";
    for (size_t i = 0; i < records.size(); ++i) {
        const auto& r = records[i];
        file << "  {\n"
             << "    \"module\": \"" << r.module << "\",\n"
             << "    \"algorithm\": \"" << r.algorithm << "\",\n"
             << "    \"inputSize\": " << r.inputSize << ",\n"
             << "    \"timeMs\": " << r.timeMs << ",\n"
             << "    \"throughput\": " << r.throughput << ",\n"
             << "    \"memoryMB\": " << r.memoryMB << ",\n"
             << "    \"precision\": " << r.precision << ",\n"
             << "    \"recall\": " << r.recall << ",\n"
             << "    \"f1Score\": " << r.f1Score << ",\n"
             << "    \"collisionRate\": " << r.collisionRate << ",\n"
             << "    \"bias\": " << r.bias << ",\n"
             << "    \"relativeError\": " << r.relativeError << ",\n"
             << "    \"notes\": \"" << r.notes << "\"\n"
             << "  }" << (i + 1 < records.size() ? "," : "") << "\n";
    }
    file << "]\n";
    file.close();
    std::cout << "Metricas exportadas a: " << filepath << "\n";
    return true;
}

double MetricsCollector::computeF1(double p, double r) {
    if (p + r == 0) return 0.0;
    return 2.0 * (p * r) / (p + r);
}

double MetricsCollector::computeMean(const std::vector<double>& v) {
    if (v.empty()) return 0.0;
    double sum = 0;
    for (double x : v) sum += x;
    return sum / v.size();
}

double MetricsCollector::computeStdDev(const std::vector<double>& v) {
    if (v.size() < 2) return 0.0;
    double m = computeMean(v);
    double acc = 0;
    for (double x : v) acc += (x - m) * (x - m);
    return std::sqrt(acc / v.size());
}
