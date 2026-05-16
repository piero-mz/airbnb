#ifndef HASH_INDEX_H
#define HASH_INDEX_H

#include <vector>
#include <string>
#include <list>

enum class HashStrategy {
    CHAINING,           // hashing con encadenamiento
    OPEN_ADDRESSING,    // hashing con direccionamiento abierto (sondeo lineal)
    UNIVERSAL           // universal hashing
};

class HashIndex {
public:
    struct Entry {
        std::string key;
        int value;       // indice del listing o de la review
        bool occupied;
        Entry() : key(""), value(-1), occupied(false) {}
        Entry(const std::string& k, int v) : key(k), value(v), occupied(true) {}
    };

private:
    HashStrategy strategy;
    int tableSize;
    double loadFactor;
    long long collisions;
    long long insertions;

    // Tablas
    std::vector<std::list<Entry>> chainTable;
    std::vector<Entry>            openTable;

    // Universal hashing parametros
    long long a, b, primeP;

    // Hash functions
    int hashChain(const std::string& key) const;
    int hashOpen(const std::string& key) const;
    int hashUniversal(const std::string& key) const;

    int nextPrime(int n) const;
    bool isPrime(int n) const;

public:
    HashIndex(HashStrategy strategy, int expectedSize, double targetLoadFactor = 0.75);

    // Operaciones
    void insert(const std::string& key, int value);
    std::vector<int> find(const std::string& key) const;

    // Metricas
    double getCollisionRate() const;
    double getMemoryUsageMB() const;
    int    getTableSize() const { return tableSize; }
    double getLoadFactor() const { return loadFactor; }
    long long getCollisions() const { return collisions; }
    long long getInsertions() const { return insertions; }

    // Utilidades
    static std::string strategyName(HashStrategy s);
    void clear();
};

#endif
