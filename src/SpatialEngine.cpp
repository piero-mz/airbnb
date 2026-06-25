#include "SpatialEngine.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <iomanip>
using namespace std;

static const double PI_S    = 3.14159265358979323846;
static const double R_EARTH = 6371.0;

// ── Haversine ─────────────────────────────────────────────────────────────────
double SpatialEngine::haversine(double lat1, double lon1, double lat2, double lon2) {
    double dLat = (lat2-lat1)*PI_S/180.0, dLon = (lon2-lon1)*PI_S/180.0;
    double a = sin(dLat/2)*sin(dLat/2)
             + cos(lat1*PI_S/180.0)*cos(lat2*PI_S/180.0)*sin(dLon/2)*sin(dLon/2);
    return R_EARTH * 2.0 * atan2(sqrt(a), sqrt(1.0-a));
}

// ── KD-Tree Build ─────────────────────────────────────────────────────────────
void SpatialEngine::build(const vector<Listing>& listings) {
    clear();
    points.reserve(listings.size());
    for (int i = 0; i < (int)listings.size(); ++i) {
        if (listings[i].latitude == 0 && listings[i].longitude == 0) continue;
        points.push_back({listings[i].latitude, listings[i].longitude, i,
                          listings[i].name.substr(0,40)});
    }
    nodes.reserve(points.size());
    root = buildRecursive(points, 0, (int)points.size()-1, 0);
}

int SpatialEngine::buildRecursive(vector<Point>& pts, int lo, int hi, int depth) {
    if (lo > hi) return -1;
    int mid = (lo+hi)/2;
    if (depth%2 == 0)
        nth_element(pts.begin()+lo, pts.begin()+mid, pts.begin()+hi+1,
            [](const Point& a, const Point& b){ return a.lat < b.lat; });
    else
        nth_element(pts.begin()+lo, pts.begin()+mid, pts.begin()+hi+1,
            [](const Point& a, const Point& b){ return a.lon < b.lon; });

    int idx = (int)nodes.size();
    nodes.emplace_back(pts[mid]);
    nodes[idx].left  = buildRecursive(pts, lo,    mid-1, depth+1);
    nodes[idx].right = buildRecursive(pts, mid+1, hi,    depth+1);
    return idx;
}

// ── KNN ───────────────────────────────────────────────────────────────────────
void SpatialEngine::knnSearch(int ni, double lat, double lon, int k,
                               vector<pair<double,int>>& heap, int depth) const {
    if (ni < 0 || ni >= (int)nodes.size()) return;
    const KDNode& node = nodes[ni];
    double dist = haversine(lat, lon, node.point.lat, node.point.lon);

    if ((int)heap.size() < k) { heap.push_back({dist, ni}); push_heap(heap.begin(), heap.end()); }
    else if (dist < heap.front().first) {
        pop_heap(heap.begin(), heap.end()); heap.back() = {dist, ni};
        push_heap(heap.begin(), heap.end());
    }

    double aq = depth%2==0 ? lat : lon, an = depth%2==0 ? node.point.lat : node.point.lon;
    int first  = (aq-an < 0) ? node.left : node.right;
    int second = (aq-an < 0) ? node.right : node.left;
    knnSearch(first, lat, lon, k, heap, depth+1);
    if ((int)heap.size() < k || abs(aq-an)*111.0 < heap.front().first)
        knnSearch(second, lat, lon, k, heap, depth+1);
}

vector<SpatialEngine::KNNResult> SpatialEngine::knn(double lat, double lon, int k) const {
    if (root < 0) return {};
    vector<pair<double,int>> heap; heap.reserve(k+1);
    knnSearch(root, lat, lon, k, heap, 0);
    sort(heap.begin(), heap.end());
    vector<KNNResult> res;
    for (auto& [d, ni] : heap) {
        const auto& p = nodes[ni].point;
        res.push_back({p.listingIdx, d, p.name, ""});
    }
    return res;
}

// ── Range Search ──────────────────────────────────────────────────────────────
void SpatialEngine::rangeRecursive(int ni, double lat, double lon, double distKm,
                                    vector<KNNResult>& res, int depth) const {
    if (ni < 0 || ni >= (int)nodes.size()) return;
    const KDNode& node = nodes[ni];
    double dist = haversine(lat, lon, node.point.lat, node.point.lon);
    if (dist <= distKm) res.push_back({node.point.listingIdx, dist, node.point.name, ""});

    double aq = depth%2==0 ? lat : lon, an = depth%2==0 ? node.point.lat : node.point.lon;
    rangeRecursive(node.left,  lat, lon, distKm, res, depth+1);
    if (abs(aq-an)*111.0 <= distKm)
        rangeRecursive(node.right, lat, lon, distKm, res, depth+1);
}

vector<SpatialEngine::KNNResult> SpatialEngine::rangeSearch(
    double lat, double lon, double distKm) const
{
    if (root < 0) return {};
    vector<KNNResult> res;
    rangeRecursive(root, lat, lon, distKm, res, 0);
    sort(res.begin(), res.end(), [](const KNNResult& a, const KNNResult& b){ return a.distKm < b.distKm; });
    return res;
}

// ── Convex Hull — Graham Scan O(n log n) ──────────────────────────────────────
double SpatialEngine::cross(const Point& O, const Point& A, const Point& B) {
    return (A.lat-O.lat)*(B.lon-O.lon) - (A.lon-O.lon)*(B.lat-O.lat);
}
double SpatialEngine::hullArea(const vector<Point>& h) {
    double area = 0; int n = (int)h.size();
    for (int i = 0; i < n; ++i) { int j=(i+1)%n; area += h[i].lat*h[j].lon - h[j].lat*h[i].lon; }
    return abs(area)/2.0 * 111.0 * 111.0;
}
double SpatialEngine::hullPerimeter(const vector<Point>& h) {
    double p = 0; int n = (int)h.size();
    for (int i = 0; i < n; ++i) { int j=(i+1)%n; p += haversine(h[i].lat, h[i].lon, h[j].lat, h[j].lon); }
    return p;
}

static SpatialEngine::HullResult grahamScan(vector<SpatialEngine::Point> pts) {
    SpatialEngine::HullResult res;
    int n = (int)pts.size();
    if (n < 3) { res.hull=pts; res.areaKm2=res.perimeterKm=0; return res; }

    int pivot = 0;
    for (int i = 1; i < n; ++i)
        if (pts[i].lat < pts[pivot].lat || (pts[i].lat == pts[pivot].lat && pts[i].lon < pts[pivot].lon))
            pivot = i;
    swap(pts[0], pts[pivot]);

    auto& p0 = pts[0];
    sort(pts.begin()+1, pts.end(), [&p0](const SpatialEngine::Point& a, const SpatialEngine::Point& b) {
        double c = (a.lat-p0.lat)*(b.lon-p0.lon) - (a.lon-p0.lon)*(b.lat-p0.lat);
        if (c != 0) return c > 0;
        double dA = (a.lat-p0.lat)*(a.lat-p0.lat)+(a.lon-p0.lon)*(a.lon-p0.lon);
        double dB = (b.lat-p0.lat)*(b.lat-p0.lat)+(b.lon-p0.lon)*(b.lon-p0.lon);
        return dA < dB;
    });

    vector<SpatialEngine::Point> hull;
    for (const auto& p : pts) {
        while (hull.size() >= 2 && SpatialEngine::cross(hull[hull.size()-2], hull.back(), p) <= 0)
            hull.pop_back();
        hull.push_back(p);
    }
    res.hull = hull;
    res.areaKm2     = SpatialEngine::hullArea(hull);
    res.perimeterKm = SpatialEngine::hullPerimeter(hull);
    return res;
}

SpatialEngine::HullResult SpatialEngine::convexHull(
    const vector<Listing>& listings, const string& neighbourhood)
{
    vector<Point> pts;
    for (int i = 0; i < (int)listings.size(); ++i) {
        const auto& l = listings[i];
        if (l.neighbourhood != neighbourhood || (l.latitude==0 && l.longitude==0)) continue;
        pts.push_back({l.latitude, l.longitude, i, l.name});
    }
    return grahamScan(pts);
}

SpatialEngine::HullResult SpatialEngine::convexHullAll(const vector<Listing>& listings) {
    vector<Point> pts; pts.reserve(listings.size());
    for (int i = 0; i < (int)listings.size(); ++i) {
        const auto& l = listings[i];
        if (l.latitude==0 && l.longitude==0) continue;
        pts.push_back({l.latitude, l.longitude, i, l.name});
    }
    return grahamScan(pts);
}

double SpatialEngine::getMemoryMB() const {
    return (nodes.size()*sizeof(KDNode) + points.size()*sizeof(Point)) / (1024.0*1024.0);
}
void SpatialEngine::clear() { nodes.clear(); points.clear(); root = -1; }
