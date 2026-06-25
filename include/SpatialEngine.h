#ifndef SPATIAL_ENGINE_H
#define SPATIAL_ENGINE_H

#include <vector>
#include <string>
#include "Listing.h"

class SpatialEngine {
public:
    struct Point {
        double lat, lon;
        int    listingIdx;
        std::string name;
    };

    struct KNNResult {
        int    listingIdx;
        double distKm;
        std::string name;
        std::string neighbourhood;
    };

    struct HullResult {
        std::vector<Point> hull;
        double areaKm2;
        double perimeterKm;
    };

    void build(const std::vector<Listing>& listings);
    std::vector<KNNResult> knn(double lat, double lon, int k) const;
    std::vector<KNNResult> rangeSearch(double lat, double lon, double distanceKm) const;

    static HullResult convexHull(const std::vector<Listing>& listings,
                                  const std::string& neighbourhood);
    static HullResult convexHullAll(const std::vector<Listing>& listings);

    static double cross(const Point& O, const Point& A, const Point& B);
    static double hullArea(const std::vector<Point>& hull);
    static double hullPerimeter(const std::vector<Point>& hull);
    static double haversine(double lat1, double lon1, double lat2, double lon2);

    int    getSize()     const { return (int)points.size(); }
    double getMemoryMB() const;
    void   clear();

private:
    struct KDNode {
        Point point;
        int left = -1, right = -1;
        KDNode(const Point& p) : point(p) {}
    };

    std::vector<KDNode> nodes;
    std::vector<Point>  points;
    int root = -1;

    int  buildRecursive(std::vector<Point>& pts, int lo, int hi, int depth);
    void knnSearch(int nodeIdx, double lat, double lon, int k,
                   std::vector<std::pair<double,int>>& heap, int depth) const;
    void rangeRecursive(int nodeIdx, double lat, double lon, double distKm,
                        std::vector<KNNResult>& result, int depth) const;
};

#endif
