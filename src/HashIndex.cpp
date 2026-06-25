#include "HashIndex.h"
#include <cmath>
#include <random>
using namespace std;

bool HashIndex::isPrime(int n) const {
    if (n < 2) return false;
    if (n < 4) return true;
    if (n % 2 == 0) return false;
    for (int i = 3; (long long)i * i <= n; i += 2)
        if (n % i == 0) return false;
    return true;
}

int HashIndex::nextPrime(int n) const {
    while (!isPrime(n)) ++n;
    return n;
}

HashIndex::HashIndex(HashStrategy strat, int expectedSize, double targetLoadFactor)
    : strategy(strat), loadFactor(targetLoadFactor),
      collisions(0), insertions(0) {

    int rawSize = static_cast<int>(std::ceil(expectedSize / targetLoadFactor));
    tableSize = nextPrime(std::max(11, rawSize));

    if (strategy == HashStrategy::CHAINING) {
        chainTable.assign(tableSize, std::list<Entry>());
    } else {
        openTable.assign(tableSize, Entry());
    }

    // Parametros para universal hashing
    primeP = 2147483647LL; // primo de Mersenne 2^31 - 1
    std::mt19937_64 rng(12345);
    std::uniform_int_distribution<long long> distA(1, primeP - 1);
    std::uniform_int_distribution<long long> distB(0, primeP - 1);
    a = distA(rng);
    b = distB(rng);
}

// Hash basico (djb2) para chaining y open addressing
int HashIndex::hashChain(const std::string& key) const {
    unsigned long h = 5381;
    for (char c : key) h = ((h << 5) + h) + static_cast<unsigned char>(c);
    return static_cast<int>(h % tableSize);
}

int HashIndex::hashOpen(const std::string& key) const {
    return hashChain(key);
}

// Universal hashing: ((a * x + b) mod p) mod m
int HashIndex::hashUniversal(const std::string& key) const {
    long long x = 0;
    for (char c : key) {
        x = (x * 257 + static_cast<unsigned char>(c)) % primeP;
    }
    long long h = ((a * x + b) % primeP) % tableSize;
    return static_cast<int>(h);
}

void HashIndex::insert(const std::string& key, int value) {
    ++insertions;

    if (strategy == HashStrategy::CHAINING) {
        int idx = hashChain(key);
        if (!chainTable[idx].empty()) ++collisions;
        chainTable[idx].push_back(Entry(key, value));

    } else if (strategy == HashStrategy::OPEN_ADDRESSING) {
        int idx = hashOpen(key);
        int probe = 0;
        bool collided = false;
        while (openTable[(idx + probe) % tableSize].occupied) {
            collided = true;
            ++probe;
            if (probe >= tableSize) return; // tabla llena
        }
        if (collided) ++collisions;
        openTable[(idx + probe) % tableSize] = Entry(key, value);

    } else { // UNIVERSAL
        int idx = hashUniversal(key);
        int probe = 0;
        bool collided = false;
        while (openTable[(idx + probe) % tableSize].occupied) {
            collided = true;
            ++probe;
            if (probe >= tableSize) return;
        }
        if (collided) ++collisions;
        openTable[(idx + probe) % tableSize] = Entry(key, value);
    }
}

std::vector<int> HashIndex::find(const std::string& key) const {
    std::vector<int> results;

    if (strategy == HashStrategy::CHAINING) {
        int idx = hashChain(key);
        for (const auto& e : chainTable[idx]) {
            if (e.key == key) results.push_back(e.value);
        }
    } else {
        int idx = (strategy == HashStrategy::UNIVERSAL) ? hashUniversal(key) : hashOpen(key);
        int probe = 0;
        while (probe < tableSize) {
            const Entry& e = openTable[(idx + probe) % tableSize];
            if (!e.occupied) break;
            if (e.key == key) results.push_back(e.value);
            ++probe;
        }
    }
    return results;
}

double HashIndex::getCollisionRate() const {
    if (insertions == 0) return 0.0;
    return static_cast<double>(collisions) / insertions;
}

double HashIndex::getMemoryUsageMB() const {
    // Estimacion aproximada
    double bytes = 0;
    if (strategy == HashStrategy::CHAINING) {
        bytes += chainTable.size() * sizeof(std::list<Entry>);
        for (const auto& bucket : chainTable) {
            for (const auto& e : bucket) {
                bytes += sizeof(Entry) + e.key.capacity();
            }
        }
    } else {
        bytes += openTable.size() * sizeof(Entry);
        for (const auto& e : openTable) {
            if (e.occupied) bytes += e.key.capacity();
        }
    }
    return bytes / (1024.0 * 1024.0);
}

std::string HashIndex::strategyName(HashStrategy s) {
    switch (s) {
        case HashStrategy::CHAINING:        return "Hash-Chaining";
        case HashStrategy::OPEN_ADDRESSING: return "Hash-OpenAddressing";
        case HashStrategy::UNIVERSAL:       return "Hash-Universal";
    }
    return "Unknown";
}

void HashIndex::clear() {
    collisions = 0;
    insertions = 0;
    if (strategy == HashStrategy::CHAINING) {
        for (auto& bucket : chainTable) bucket.clear();
    } else {
        for (auto& e : openTable) { e.occupied = false; e.key.clear(); e.value = -1; }
    }
}
