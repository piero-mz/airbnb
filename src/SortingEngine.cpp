#include "SortingEngine.h"
#include <algorithm>
#include <cmath>
using namespace std;

double SortingEngine::getValue(const Listing& l, SortField field) {
    switch (field) {
        case SortField::PRICE:             return l.price;
        case SortField::RATING:            return l.review_scores_rating;
        case SortField::NUMBER_OF_REVIEWS: return l.number_of_reviews;
        case SortField::AVAILABILITY:      return l.availability_365;
        case SortField::MINIMUM_NIGHTS:    return l.minimum_nights;
    }
    return 0.0;
}

std::function<bool(const Listing&, const Listing&)> SortingEngine::getComparator(SortField field) {
    return [field](const Listing& a, const Listing& b) {
        return getValue(a, field) < getValue(b, field);
    };
}

std::string SortingEngine::fieldToString(SortField field) {
    switch (field) {
        case SortField::PRICE:             return "price";
        case SortField::RATING:            return "rating";
        case SortField::NUMBER_OF_REVIEWS: return "number_of_reviews";
        case SortField::AVAILABILITY:      return "availability_365";
        case SortField::MINIMUM_NIGHTS:    return "minimum_nights";
    }
    return "unknown";
}

// ============== QuickSort ==============
int SortingEngine::partition(std::vector<Listing>& v, int low, int high,
                             std::function<bool(const Listing&, const Listing&)> cmp) {
    // Mediana de tres para mejor pivote
    int mid = low + (high - low) / 2;
    if (cmp(v[high], v[low])) std::swap(v[low], v[high]);
    if (cmp(v[mid], v[low]))  std::swap(v[low], v[mid]);
    if (cmp(v[high], v[mid])) std::swap(v[mid], v[high]);

    Listing pivot = v[high];
    int i = low - 1;
    for (int j = low; j < high; ++j) {
        if (cmp(v[j], pivot)) {
            ++i;
            std::swap(v[i], v[j]);
        }
    }
    std::swap(v[i + 1], v[high]);
    return i + 1;
}

void SortingEngine::quickSortRec(std::vector<Listing>& v, int low, int high,
                                 std::function<bool(const Listing&, const Listing&)> cmp) {
    if (low < high) {
        int p = partition(v, low, high, cmp);
        quickSortRec(v, low, p - 1, cmp);
        quickSortRec(v, p + 1, high, cmp);
    }
}

void SortingEngine::quickSort(std::vector<Listing>& v, SortField field) {
    if (v.empty()) return;
    quickSortRec(v, 0, static_cast<int>(v.size()) - 1, getComparator(field));
}

// ============== MergeSort ==============
void SortingEngine::merge(std::vector<Listing>& v, int l, int m, int r,
                          std::function<bool(const Listing&, const Listing&)> cmp) {
    int n1 = m - l + 1, n2 = r - m;
    std::vector<Listing> L(v.begin() + l, v.begin() + m + 1);
    std::vector<Listing> R(v.begin() + m + 1, v.begin() + r + 1);

    int i = 0, j = 0, k = l;
    while (i < n1 && j < n2) {
        if (cmp(L[i], R[j])) v[k++] = L[i++];
        else                 v[k++] = R[j++];
    }
    while (i < n1) v[k++] = L[i++];
    while (j < n2) v[k++] = R[j++];
}

void SortingEngine::mergeSortRec(std::vector<Listing>& v, int l, int r,
                                 std::function<bool(const Listing&, const Listing&)> cmp) {
    if (l < r) {
        int m = l + (r - l) / 2;
        mergeSortRec(v, l, m, cmp);
        mergeSortRec(v, m + 1, r, cmp);
        merge(v, l, m, r, cmp);
    }
}

void SortingEngine::mergeSort(std::vector<Listing>& v, SortField field) {
    if (v.empty()) return;
    mergeSortRec(v, 0, static_cast<int>(v.size()) - 1, getComparator(field));
}

// ============== HeapSort ==============
void SortingEngine::heapify(std::vector<Listing>& v, int n, int i,
                            std::function<bool(const Listing&, const Listing&)> cmp) {
    int largest = i;
    int l = 2 * i + 1, r = 2 * i + 2;
    if (l < n && cmp(v[largest], v[l])) largest = l;
    if (r < n && cmp(v[largest], v[r])) largest = r;
    if (largest != i) {
        std::swap(v[i], v[largest]);
        heapify(v, n, largest, cmp);
    }
}

void SortingEngine::heapSort(std::vector<Listing>& v, SortField field) {
    auto cmp = getComparator(field);
    int n = static_cast<int>(v.size());
    for (int i = n / 2 - 1; i >= 0; --i) heapify(v, n, i, cmp);
    for (int i = n - 1; i > 0; --i) {
        std::swap(v[0], v[i]);
        heapify(v, i, 0, cmp);
    }
}

// ============== BubbleSort ==============
void SortingEngine::bubbleSort(std::vector<Listing>& v, SortField field) {
    auto cmp = getComparator(field);
    int n = static_cast<int>(v.size());
    for (int i = 0; i < n - 1; ++i) {
        bool swapped = false;
        for (int j = 0; j < n - i - 1; ++j) {
            if (cmp(v[j + 1], v[j])) {
                std::swap(v[j], v[j + 1]);
                swapped = true;
            }
        }
        if (!swapped) break;
    }
}

// ============== IntroSort (Quick + Heap + Insertion) ==============
void SortingEngine::insertionSort(std::vector<Listing>& v, int low, int high,
                                  std::function<bool(const Listing&, const Listing&)> cmp) {
    for (int i = low + 1; i <= high; ++i) {
        Listing key = v[i];
        int j = i - 1;
        while (j >= low && cmp(key, v[j])) {
            v[j + 1] = v[j];
            --j;
        }
        v[j + 1] = key;
    }
}

void SortingEngine::introSortRec(std::vector<Listing>& v, int low, int high, int depthLimit,
                                 std::function<bool(const Listing&, const Listing&)> cmp) {
    int size = high - low + 1;
    if (size < 16) {
        insertionSort(v, low, high, cmp);
        return;
    }
    if (depthLimit == 0) {
        // Cambiar a heapsort sobre el subrango
        std::vector<Listing> sub(v.begin() + low, v.begin() + high + 1);
        int n = static_cast<int>(sub.size());
        for (int i = n / 2 - 1; i >= 0; --i) heapify(sub, n, i, cmp);
        for (int i = n - 1; i > 0; --i) {
            std::swap(sub[0], sub[i]);
            heapify(sub, i, 0, cmp);
        }
        for (int i = 0; i < n; ++i) v[low + i] = sub[i];
        return;
    }
    int p = partition(v, low, high, cmp);
    introSortRec(v, low, p - 1, depthLimit - 1, cmp);
    introSortRec(v, p + 1, high, depthLimit - 1, cmp);
}

void SortingEngine::introSort(std::vector<Listing>& v, SortField field) {
    if (v.empty()) return;
    int depthLimit = 2 * static_cast<int>(std::log2(v.size()));
    introSortRec(v, 0, static_cast<int>(v.size()) - 1, depthLimit, getComparator(field));
}

// ============== Busqueda Binaria ==============
int SortingEngine::binarySearchIterative(const std::vector<Listing>& v, double target, SortField field) {
    int l = 0, r = static_cast<int>(v.size()) - 1;
    while (l <= r) {
        int m = l + (r - l) / 2;
        double val = getValue(v[m], field);
        if (std::abs(val - target) < 1e-9) return m;
        if (val < target) l = m + 1;
        else              r = m - 1;
    }
    return -1;
}

int SortingEngine::binarySearchRecHelper(const std::vector<Listing>& v, int l, int r,
                                         double target, SortField field) {
    if (l > r) return -1;
    int m = l + (r - l) / 2;
    double val = getValue(v[m], field);
    if (std::abs(val - target) < 1e-9) return m;
    if (val < target) return binarySearchRecHelper(v, m + 1, r, target, field);
    return binarySearchRecHelper(v, l, m - 1, target, field);
}

int SortingEngine::binarySearchRecursive(const std::vector<Listing>& v, double target, SortField field) {
    return binarySearchRecHelper(v, 0, static_cast<int>(v.size()) - 1, target, field);
}

int SortingEngine::binarySearchInterpolation(const std::vector<Listing>& v, double target, SortField field) {
    int l = 0, r = static_cast<int>(v.size()) - 1;
    while (l <= r) {
        double lv = getValue(v[l], field);
        double rv = getValue(v[r], field);
        if (l == r) {
            if (std::abs(lv - target) < 1e-9) return l;
            return -1;
        }
        if (std::abs(rv - lv) < 1e-9) return -1;
        if (target < lv || target > rv) return -1;

        int pos = l + static_cast<int>(((target - lv) / (rv - lv)) * (r - l));
        if (pos < l || pos > r) return -1;
        double pv = getValue(v[pos], field);
        if (std::abs(pv - target) < 1e-9) return pos;
        if (pv < target) l = pos + 1;
        else             r = pos - 1;
    }
    return -1;
}
