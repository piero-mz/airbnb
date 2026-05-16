#ifndef SORTING_ENGINE_H
#define SORTING_ENGINE_H

#include <vector>
#include <functional>
#include <string>
#include "Listing.h"

enum class SortField {
    PRICE,
    RATING,
    NUMBER_OF_REVIEWS,
    AVAILABILITY,
    MINIMUM_NIGHTS
};

class SortingEngine {
private:
    // Comparadores
    static std::function<bool(const Listing&, const Listing&)> getComparator(SortField field);

    // QuickSort
    static void quickSortRec(std::vector<Listing>& v, int low, int high,
                             std::function<bool(const Listing&, const Listing&)> cmp);
    static int partition(std::vector<Listing>& v, int low, int high,
                         std::function<bool(const Listing&, const Listing&)> cmp);

    // MergeSort
    static void mergeSortRec(std::vector<Listing>& v, int l, int r,
                             std::function<bool(const Listing&, const Listing&)> cmp);
    static void merge(std::vector<Listing>& v, int l, int m, int r,
                      std::function<bool(const Listing&, const Listing&)> cmp);

    // HeapSort
    static void heapify(std::vector<Listing>& v, int n, int i,
                        std::function<bool(const Listing&, const Listing&)> cmp);

    // IntroSort
    static void introSortRec(std::vector<Listing>& v, int low, int high, int depthLimit,
                             std::function<bool(const Listing&, const Listing&)> cmp);
    static void insertionSort(std::vector<Listing>& v, int low, int high,
                              std::function<bool(const Listing&, const Listing&)> cmp);

    static double getValue(const Listing& l, SortField field);

public:
    // Algoritmos de ordenamiento
    static void quickSort(std::vector<Listing>& v, SortField field);
    static void heapSort(std::vector<Listing>& v, SortField field);
    static void mergeSort(std::vector<Listing>& v, SortField field);
    static void bubbleSort(std::vector<Listing>& v, SortField field);
    static void introSort(std::vector<Listing>& v, SortField field);

    // Busqueda binaria (sobre vector ordenado)
    static int binarySearchIterative(const std::vector<Listing>& v, double target, SortField field);
    static int binarySearchRecursive(const std::vector<Listing>& v, double target, SortField field);
    static int binarySearchInterpolation(const std::vector<Listing>& v, double target, SortField field);

    // Util
    static std::string fieldToString(SortField field);

private:
    static int binarySearchRecHelper(const std::vector<Listing>& v, int l, int r,
                                     double target, SortField field);
};

#endif
