#ifndef METRICS_COLLECTOR_H
#define METRICS_COLLECTOR_H

#include <string>
#include <vector>
#include <chrono>

struct MetricRecord {
    std::string module;       // M1, M2, M3
    std::string algorithm;    // QuickSort, KMP, MonteCarlo, etc.
    int inputSize;            // tamano de los datos procesados
    double timeMs;            // tiempo en milisegundos
    double throughput;        // ops/s
    double memoryMB;          // memoria estimada
    double precision;         // 0..1
    double recall;            // 0..1
    double f1Score;           // 0..1
    double collisionRate;     // 0..1
    double bias;              // sesgo
    double relativeError;     // %
    std::string notes;
};

class MetricsCollector {
private:
    std::vector<MetricRecord> records;
    std::chrono::high_resolution_clock::time_point startTime;
    bool timerRunning;

public:
    MetricsCollector();

    // Cronometro
    void startTimer();
    double stopTimer(); // devuelve ms

    // Registrar
    void addRecord(const MetricRecord& r);

    // Reportes
    void printAll() const;
    void printByModule(const std::string& module) const;
    bool exportToCSV(const std::string& filepath) const;
    bool exportToJSON(const std::string& filepath) const;

    // Helpers de calculo
    static double computeF1(double precision, double recall);
    static double computeMean(const std::vector<double>& v);
    static double computeStdDev(const std::vector<double>& v);

    void clear() { records.clear(); }
    size_t size() const { return records.size(); }
};

#endif
