#pragma GCC optimize("O3,unroll-loops")

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

using std::array;
using std::cin;
using std::cout;
using std::fixed;
using std::setprecision;
using std::size_t;
using std::string;
using std::vector;

using ld = double;
using SteadyClock = std::chrono::steady_clock;

// Epsilon roles:
// - dedup_eps: point/parameter deduplication and canonicalization.
// - sep_eps: separation / touching decisions.
// - bound_eps: boundary classification against convex cells / union.
static constexpr ld dedup_eps = 1e-12;
static constexpr ld sep_eps = 1e-10;
static constexpr ld bound_eps = 5e-10;

static inline ld fast_abs(ld x) { return x < 0 ? -x : x; }

static inline bool localProfileEnabled() {
    static const bool enabled = []() {
        const char* env = std::getenv("HUAWEI_PROFILE");
        return env != nullptr && env[0] != '\0' && env[0] != '0';
    }();
    return enabled;
}

static inline bool localForceGeneralEnabled() {
    static const bool enabled = []() {
        const char* env = std::getenv("HUAWEI_FORCE_GENERAL");
        return env != nullptr && env[0] != '\0' && env[0] != '0';
    }();
    return enabled;
}

static inline double elapsedMs(const SteadyClock::time_point& t0) {
    return std::chrono::duration<double, std::milli>(SteadyClock::now() - t0).count();
}

struct Pt {
    ld x = 0;
    ld y = 0;

    Pt() = default;
    Pt(ld x_, ld y_) : x(x_), y(y_) {}

    Pt operator+(const Pt& o) const { return {x + o.x, y + o.y}; }
    Pt operator-(const Pt& o) const { return {x - o.x, y - o.y}; }
    Pt operator*(ld k) const { return {x * k, y * k}; }
    Pt operator/(ld k) const { return {x / k, y / k}; }
};

static inline ld dot(const Pt& a, const Pt& b) { return a.x * b.x + a.y * b.y; }
static inline ld cross(const Pt& a, const Pt& b) { return a.x * b.y - a.y * b.x; }
static inline ld cross(const Pt& a, const Pt& b, const Pt& c) { return cross(b - a, c - a); }
static inline ld norm2(const Pt& a) { return dot(a, a); }
static inline ld dist2(const Pt& a, const Pt& b) { return norm2(a - b); }

struct Box {
    ld minx;
    ld maxx;
    ld miny;
    ld maxy;

    Box() {
        minx = miny = std::numeric_limits<ld>::infinity();
        maxx = maxy = -std::numeric_limits<ld>::infinity();
    }

    void add(const Pt& p) {
        if (p.x < minx) minx = p.x;
        if (p.x > maxx) maxx = p.x;
        if (p.y < miny) miny = p.y;
        if (p.y > maxy) maxy = p.y;
    }

    bool contains(const Pt& p, ld e = 0) const {
        return p.x >= minx - e && p.x <= maxx + e && p.y >= miny - e && p.y <= maxy + e;
    }
};

static inline bool boxOverlap(const Box& a, const Box& b, ld e = 0) {
    if (a.maxx < b.minx - e || b.maxx < a.minx - e) return false;
    if (a.maxy < b.miny - e || b.maxy < a.miny - e) return false;
    return true;
}

static inline bool boxContains(const Box& outer, const Box& inner, ld e = 0) {
    return outer.minx <= inner.minx + e && outer.maxx >= inner.maxx - e &&
           outer.miny <= inner.miny + e && outer.maxy >= inner.maxy - e;
}

static Box boxOf(const vector<Pt>& p) {
    Box b;
    for (const auto& v : p) b.add(v);
    return b;
}

static inline Box mergeBox(const Box& a, const Box& b) {
    Box c;
    c.minx = std::min(a.minx, b.minx);
    c.maxx = std::max(a.maxx, b.maxx);
    c.miny = std::min(a.miny, b.miny);
    c.maxy = std::max(a.maxy, b.maxy);
    return c;
}

static ld polygonArea2(const vector<Pt>& p) {
    ld s = 0;
    int n = (int)p.size();
    for (int i = 0; i < n; ++i) s += cross(p[i], p[(i + 1) % n]);
    return s;
}

static inline bool samePt(const Pt& a, const Pt& b, ld e = dedup_eps) {
    return fast_abs(a.x - b.x) <= e && fast_abs(a.y - b.y) <= e;
}

static inline bool lexPt(const Pt& a, const Pt& b, ld e = dedup_eps) {
    if (fast_abs(a.x - b.x) > e) return a.x < b.x;
    return a.y < b.y - e;
}

static inline void rotateToCanonicalStart(vector<Pt>& poly) {
    if (poly.empty()) return;
    int best = 0;
    for (int i = 1; i < (int)poly.size(); ++i) {
        if (lexPt(poly[i], poly[best])) best = i;
    }
    std::rotate(poly.begin(), poly.begin() + best, poly.end());
}

// Safe cleanup only: remove exact consecutive duplicates and repeated closing point.
static vector<Pt> cleanPolygon(const vector<Pt>& poly) {
    vector<Pt> out;
    out.reserve(poly.size());
    for (const auto& p : poly) {
        if (out.empty() || !samePt(out.back(), p)) out.push_back(p);
    }
    if (out.size() > 1 && samePt(out.front(), out.back())) out.pop_back();
    return out.size() >= 3 ? out : poly;
}

static bool isConvexCCW(const vector<Pt>& p) {
    int n = (int)p.size();
    if (n < 3) return false;
    ld s = 0;
    for (int i = 0; i < n; ++i) {
        ld c = cross(p[i], p[(i + 1) % n], p[(i + 2) % n]);
        if (fast_abs(c) <= sep_eps) continue;
        if (s == 0) s = c;
        else if (c * s < 0) return false;
    }
    return true;
}

static vector<Pt> convexHull(vector<Pt> pts) {
    std::sort(pts.begin(), pts.end(), [](const Pt& a, const Pt& b) { return lexPt(a, b); });
    vector<Pt> uniq;
    uniq.reserve(pts.size());
    for (const auto& p : pts) {
        if (uniq.empty() || !samePt(uniq.back(), p)) uniq.push_back(p);
    }
    pts.swap(uniq);
    if (pts.size() <= 1) return pts;

    vector<Pt> lower;
    vector<Pt> upper;
    lower.reserve(pts.size());
    upper.reserve(pts.size());

    for (const auto& p : pts) {
        while (lower.size() >= 2 && cross(lower[lower.size() - 2], lower.back(), p) <= sep_eps) lower.pop_back();
        lower.push_back(p);
    }
    for (int i = (int)pts.size() - 1; i >= 0; --i) {
        const auto& p = pts[i];
        while (upper.size() >= 2 && cross(upper[upper.size() - 2], upper.back(), p) <= sep_eps) upper.pop_back();
        upper.push_back(p);
    }

    lower.pop_back();
    upper.pop_back();
    lower.insert(lower.end(), upper.begin(), upper.end());
    if (lower.size() >= 3 && polygonArea2(lower) < 0) std::reverse(lower.begin(), lower.end());
    rotateToCanonicalStart(lower);
    return lower;
}

static bool pointInTriangleInclusive(const Pt& p, const Pt& a, const Pt& b, const Pt& c) {
    ld c1 = cross(a, b, p);
    ld c2 = cross(b, c, p);
    ld c3 = cross(c, a, p);
    bool nonneg = (c1 >= -bound_eps && c2 >= -bound_eps && c3 >= -bound_eps);
    bool nonpos = (c1 <= bound_eps && c2 <= bound_eps && c3 <= bound_eps);
    return nonneg || nonpos;
}

static vector<array<Pt, 3>> triangulateEarClipping(vector<Pt> poly) {
    vector<array<Pt, 3>> tris;
    int n = (int)poly.size();
    if (n < 3) return tris;
    if (polygonArea2(poly) < 0) std::reverse(poly.begin(), poly.end());
    if (n == 3) {
        tris.push_back({poly[0], poly[1], poly[2]});
        return tris;
    }

    bool allConvex = true;
    for (int i = 0; i < n; ++i) {
        if (cross(poly[(i - 1 + n) % n], poly[i], poly[(i + 1) % n]) <= sep_eps) {
            allConvex = false;
            break;
        }
    }
    if (allConvex) {
        tris.reserve(n - 2);
        for (int i = 1; i + 1 < n; ++i) tris.push_back({poly[0], poly[i], poly[i + 1]});
        return tris;
    }

    vector<int> prv(n), nxt(n);
    vector<char> alive(n, 1), reflex(n, 0), ear(n, 0);
    std::deque<int> earQueue;
    for (int i = 0; i < n; ++i) {
        prv[i] = (i - 1 + n) % n;
        nxt[i] = (i + 1) % n;
    }

    auto refreshReflex = [&](int i) {
        if (!alive[i]) return;
        reflex[i] = cross(poly[prv[i]], poly[i], poly[nxt[i]]) <= sep_eps;
    };

    auto isEar = [&](int i) {
        if (!alive[i] || reflex[i]) return false;
        int ip = prv[i];
        int in = nxt[i];
        const Pt& a = poly[ip];
        const Pt& b = poly[i];
        const Pt& c = poly[in];

        Box triBox;
        triBox.add(a);
        triBox.add(b);
        triBox.add(c);

        for (int j = 0; j < n; ++j) {
            if (!alive[j] || !reflex[j] || j == ip || j == i || j == in) continue;
            if (!triBox.contains(poly[j], bound_eps)) continue;
            if (pointInTriangleInclusive(poly[j], a, b, c)) return false;
        }
        return true;
    };

    auto refreshEar = [&](int i) {
        if (!alive[i]) {
            ear[i] = 0;
            return;
        }
        ear[i] = isEar(i) ? 1 : 0;
        if (ear[i]) earQueue.push_back(i);
    };

    for (int i = 0; i < n; ++i) refreshReflex(i);
    for (int i = 0; i < n; ++i) refreshEar(i);

    int aliveCount = n;
    int guard = 0;
    tris.reserve(n - 2);

    while (aliveCount > 3 && guard < n * n * 6) {
        bool cut = false;
        while (!earQueue.empty()) {
            int i = earQueue.front();
            earQueue.pop_front();
            if (!alive[i]) continue;
            if (!ear[i]) continue;
            if (!isEar(i)) {
                ear[i] = 0;
                continue;
            }
            int ip = prv[i];
            int in = nxt[i];
            tris.push_back({poly[ip], poly[i], poly[in]});

            alive[i] = 0;
            ear[i] = 0;
            nxt[ip] = in;
            prv[in] = ip;
            --aliveCount;

            refreshReflex(ip);
            refreshReflex(in);
            refreshEar(ip);
            refreshEar(in);
            cut = true;
            break;
        }
        if (!cut) {
            for (int i = 0; i < n; ++i) {
                if (!alive[i]) continue;
                refreshReflex(i);
                refreshEar(i);
            }
        }
        if (!cut) break;
        ++guard;
    }

    vector<int> rest;
    rest.reserve(3);
    for (int i = 0; i < n; ++i) {
        if (alive[i]) rest.push_back(i);
    }
    if ((int)rest.size() == 3) {
        tris.push_back({poly[rest[0]], poly[rest[1]], poly[rest[2]]});
    } else {
        vector<Pt> fallback;
        fallback.reserve(rest.size());
        for (int id : rest) fallback.push_back(poly[id]);
        if (polygonArea2(fallback) < 0) std::reverse(fallback.begin(), fallback.end());
        for (int i = 1; i + 1 < (int)fallback.size(); ++i) {
            if (fast_abs(cross(fallback[0], fallback[i], fallback[i + 1])) > sep_eps) {
                tris.push_back({fallback[0], fallback[i], fallback[i + 1]});
            }
        }
    }
    return tris;
}

static vector<Pt> triangleToPolygon(const array<Pt, 3>& tri) {
    vector<Pt> poly = {tri[0], tri[1], tri[2]};
    if (polygonArea2(poly) < 0) std::reverse(poly.begin(), poly.end());
    rotateToCanonicalStart(poly);
    return poly;
}

static bool shareFullEdge(const vector<Pt>& a, const vector<Pt>& b) {
    int na = (int)a.size();
    int nb = (int)b.size();
    for (int i = 0; i < na; ++i) {
        Pt a0 = a[i];
        Pt a1 = a[(i + 1) % na];
        for (int j = 0; j < nb; ++j) {
            Pt b0 = b[j];
            Pt b1 = b[(j + 1) % nb];
            if (samePt(a0, b1) && samePt(a1, b0)) return true;
        }
    }
    return false;
}

static bool tryMergeConvexParts(const vector<Pt>& a, const vector<Pt>& b, vector<Pt>& merged) {
    if (!shareFullEdge(a, b)) return false;

    vector<Pt> pts = a;
    pts.insert(pts.end(), b.begin(), b.end());
    merged = convexHull(std::move(pts));
    if (merged.size() < 3) return false;

    ld areaA = fast_abs(polygonArea2(a)) * 0.5;
    ld areaB = fast_abs(polygonArea2(b)) * 0.5;
    ld areaMerged = fast_abs(polygonArea2(merged)) * 0.5;
    ld tol = 1e-9 * std::max<ld>(1.0, std::max(areaMerged, areaA + areaB));
    return fast_abs(areaMerged - (areaA + areaB)) <= tol;
}

struct EdgeKey {
    long long ax = 0;
    long long ay = 0;
    long long bx = 0;
    long long by = 0;

    bool operator==(const EdgeKey& o) const {
        return ax == o.ax && ay == o.ay && bx == o.bx && by == o.by;
    }
};

struct EdgeKeyHash {
    std::size_t operator()(const EdgeKey& k) const noexcept {
        std::size_t h = (std::size_t)k.ax;
        auto mix = [&](std::uint64_t v) {
            h ^= (std::size_t)v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
        };
        mix((std::uint64_t)k.ay);
        mix((std::uint64_t)k.bx);
        mix((std::uint64_t)k.by);
        return h;
    }
};

static inline long long quantizeCoord(ld x) {
    static constexpr ld sigStep = 1e-9;
    return std::llround(x / sigStep);
}

static EdgeKey makeEdgeKey(const Pt& a, const Pt& b) {
    long long ax = quantizeCoord(a.x);
    long long ay = quantizeCoord(a.y);
    long long bx = quantizeCoord(b.x);
    long long by = quantizeCoord(b.y);
    if (ax > bx || (ax == bx && ay > by)) {
        std::swap(ax, bx);
        std::swap(ay, by);
    }
    return {ax, ay, bx, by};
}

static vector<vector<Pt>> mergeConvexPartsByAdjacency(const vector<array<Pt, 3>>& tris) {
    if (tris.empty()) return {};
    if (tris.size() == 1) return {triangleToPolygon(tris[0])};

    vector<vector<Pt>> parts;
    parts.reserve(tris.size());
    for (const auto& tri : tris) parts.push_back(triangleToPolygon(tri));

    int n = (int)parts.size();
    vector<vector<int>> neighbors(n);
    std::unordered_map<EdgeKey, int, EdgeKeyHash> edgeOwner;
    edgeOwner.reserve(n * 4 + 1);

    for (int i = 0; i < n; ++i) {
        for (int e = 0; e < 3; ++e) {
            EdgeKey key = makeEdgeKey(parts[i][e], parts[i][(e + 1) % 3]);
            auto it = edgeOwner.find(key);
            if (it == edgeOwner.end()) {
                edgeOwner.emplace(key, i);
            } else {
                int j = it->second;
                neighbors[i].push_back(j);
                neighbors[j].push_back(i);
            }
        }
    }

    std::deque<std::pair<int, int>> work;
    for (int i = 0; i < n; ++i) {
        for (int j : neighbors[i]) {
            if (i < j) work.push_back({i, j});
        }
    }

    vector<char> alive(n, 1);
    while (!work.empty()) {
        auto [i, j] = work.front();
        work.pop_front();
        if (!alive[i] || !alive[j]) continue;
        if (!shareFullEdge(parts[i], parts[j])) continue;

        vector<Pt> merged;
        if (!tryMergeConvexParts(parts[i], parts[j], merged)) continue;

        alive[j] = 0;
        parts[i] = std::move(merged);

        vector<int> cand = neighbors[i];
        cand.insert(cand.end(), neighbors[j].begin(), neighbors[j].end());
        neighbors[i].clear();

        for (int nb : cand) {
            if (!alive[nb] || nb == i || nb == j) continue;
            if (!shareFullEdge(parts[i], parts[nb])) continue;
            neighbors[i].push_back(nb);
            neighbors[nb].push_back(i);
            if (i < nb) work.push_back({i, nb});
            else work.push_back({nb, i});
        }
    }

    vector<vector<Pt>> merged;
    merged.reserve(n);
    for (int i = 0; i < n; ++i) {
        if (alive[i]) merged.push_back(std::move(parts[i]));
    }
    return merged;
}

static vector<vector<Pt>> decomposeToConvexParts(const vector<Pt>& poly) {
    if (poly.size() < 3) return {};
    if (isConvexCCW(poly)) return {poly};

    auto tris = triangulateEarClipping(poly);
    return mergeConvexPartsByAdjacency(tris);
}

struct HalfPlane {
    Pt n;   // unit outward normal for CCW polygon
    ld rhs; // dot(n, edge_point)
};

struct PolyCell {
    vector<Pt> p;
    vector<HalfPlane> hp;
    Box box;
    ld area = 0;
};

static void buildHalfPlanes(PolyCell& c) {
    int n = (int)c.p.size();
    c.hp.resize(n);
    for (int i = 0; i < n; ++i) {
        Pt a = c.p[i];
        Pt b = c.p[(i + 1) % n];
        Pt e = b - a;
        ld len = std::sqrt(std::max<ld>(0, norm2(e)));
        Pt out = (len <= dedup_eps ? Pt{0, 0} : Pt{e.y / len, -e.x / len}); // CCW outward
        c.hp[i] = {out, dot(out, a)};
    }
}

static vector<Pt> negatePolygon(vector<Pt> poly) {
    for (auto& p : poly) {
        p.x = -p.x;
        p.y = -p.y;
    }
    if (polygonArea2(poly) < 0) std::reverse(poly.begin(), poly.end());
    rotateToCanonicalStart(poly);
    return poly;
}

static vector<Pt> minkowskiSumConvex(vector<Pt> a, vector<Pt> b) {
    rotateToCanonicalStart(a);
    rotateToCanonicalStart(b);

    int n = (int)a.size();
    int m = (int)b.size();
    vector<Pt> res;
    res.reserve(n + m + 1);
    res.push_back(a[0] + b[0]);

    int i = 0;
    int j = 0;
    while (i < n || j < m) {
        bool advA = false;
        bool advB = false;
        if (i == n) {
            advB = true;
        } else if (j == m) {
            advA = true;
        } else {
            Pt ea = a[(i + 1) % n] - a[i];
            Pt eb = b[(j + 1) % m] - b[j];
            ld cr = cross(ea, eb);
            if (cr >= -sep_eps) advA = true;
            if (cr <= sep_eps) advB = true;
        }

        if (advA) ++i;
        if (advB) ++j;
        res.push_back(a[i % n] + b[j % m]);
    }

    if (!res.empty()) res.pop_back();
    return convexHull(std::move(res));
}

static PolyCell convexPairMinkowskiCell(const vector<Pt>& pa, const vector<Pt>& pb) {
    vector<Pt> hull = minkowskiSumConvex(pa, negatePolygon(pb));
    PolyCell res;
    if (hull.size() >= 3) {
        ld a2 = polygonArea2(hull);
        if (fast_abs(a2) > sep_eps) {
            if (a2 < 0) std::reverse(hull.begin(), hull.end());
            rotateToCanonicalStart(hull);
            res.box = boxOf(hull);
            res.area = fast_abs(a2) * 0.5;
            res.p = std::move(hull);
            buildHalfPlanes(res);
        }
    }
    return res;
}

struct CellSignature {
    int n = 0;
    long long area = 0;
    long long minx = 0;
    long long maxx = 0;
    long long miny = 0;
    long long maxy = 0;
    std::uint64_t edgeHash = 0;

    bool operator==(const CellSignature& o) const {
        return n == o.n && area == o.area && minx == o.minx && maxx == o.maxx && miny == o.miny &&
               maxy == o.maxy && edgeHash == o.edgeHash;
    }
};

struct CellSignatureHash {
    std::size_t operator()(const CellSignature& s) const noexcept {
        std::size_t h = (std::size_t)s.edgeHash;
        auto mix = [&](std::uint64_t v) {
            h ^= (std::size_t)v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
        };
        mix((std::uint64_t)(std::uint32_t)s.n);
        mix((std::uint64_t)s.area);
        mix((std::uint64_t)s.minx);
        mix((std::uint64_t)s.maxx);
        mix((std::uint64_t)s.miny);
        mix((std::uint64_t)s.maxy);
        return h;
    }
};

static inline long long quantizeSignature(ld x) {
    static constexpr ld sigStep = 1e-9;
    return std::llround(x / sigStep);
}

static CellSignature buildCellSignature(const PolyCell& cell) {
    CellSignature sig;
    sig.n = (int)cell.p.size();
    sig.area = quantizeSignature(cell.area);
    sig.minx = quantizeSignature(cell.box.minx);
    sig.maxx = quantizeSignature(cell.box.maxx);
    sig.miny = quantizeSignature(cell.box.miny);
    sig.maxy = quantizeSignature(cell.box.maxy);

    std::uint64_t edgeHash = 1469598103934665603ull;
    for (size_t i = 0; i < cell.p.size(); ++i) {
        Pt e = cell.p[(i + 1) % cell.p.size()] - cell.p[i];
        std::uint64_t dx = (std::uint64_t)quantizeSignature(e.x);
        std::uint64_t dy = (std::uint64_t)quantizeSignature(e.y);
        edgeHash ^= dx + 0x9e3779b97f4a7c15ull + (edgeHash << 6) + (edgeHash >> 2);
        edgeHash ^= dy + 0x9e3779b97f4a7c15ull + (edgeHash << 6) + (edgeHash >> 2);
    }
    sig.edgeHash = edgeHash;
    return sig;
}

static bool cellEquivalent(const PolyCell& a, const PolyCell& b) {
    if (a.p.size() != b.p.size()) return false;
    if (fast_abs(a.area - b.area) > sep_eps) return false;
    if (!boxContains(a.box, b.box, bound_eps) || !boxContains(b.box, a.box, bound_eps)) return false;
    for (size_t i = 0; i < a.p.size(); ++i) {
        if (!samePt(a.p[i], b.p[i])) return false;
    }
    return true;
}

static int pointInConvexRobust(const PolyCell& poly, const Pt& q, ld eps = bound_eps) {
    if (!poly.box.contains(q, eps)) return 0;
    bool on = false;
    for (const auto& h : poly.hp) {
        ld d = dot(h.n, q) - h.rhs; // inside => d <= 0
        if (d > eps) return 0;
        if (fast_abs(d) <= eps) on = true;
    }
    return on ? 1 : 2;
}

static bool cellContainedIn(const PolyCell& small, const PolyCell& large) {
    if (!boxOverlap(small.box, large.box, bound_eps)) return false;
    for (const auto& v : small.p) {
        if (pointInConvexRobust(large, v, bound_eps) == 0) return false;
    }
    return true;
}

static bool cellHasStrictVertexInside(const PolyCell& small, const PolyCell& large) {
    for (const auto& v : small.p) {
        if (pointInConvexRobust(large, v, bound_eps * 0.5) == 2) return true;
    }
    return false;
}

static bool cellHasStrictInteriorWitness(const PolyCell& small, const PolyCell& large) {
    if (cellHasStrictVertexInside(small, large)) return true;

    int n = (int)small.p.size();
    for (int i = 0; i < n; ++i) {
        Pt mid = (small.p[i] + small.p[(i + 1) % n]) * 0.5;
        if (pointInConvexRobust(large, mid, bound_eps * 0.5) == 2) return true;
    }

    Pt centroid{0, 0};
    for (const auto& v : small.p) centroid = centroid + v;
    centroid = centroid / (ld)n;
    return pointInConvexRobust(large, centroid, bound_eps * 0.5) == 2;
}

static vector<PolyCell> dedupExactCells(vector<PolyCell> cells) {
    vector<PolyCell> uniq;
    uniq.reserve(cells.size());
    std::unordered_map<CellSignature, vector<int>, CellSignatureHash> buckets;
    buckets.reserve(cells.size() * 2 + 1);

    for (auto& cell : cells) {
        CellSignature sig = buildCellSignature(cell);
        auto& bucket = buckets[sig];
        bool dup = false;
        for (int id : bucket) {
            if (cellEquivalent(uniq[id], cell)) {
                dup = true;
                break;
            }
        }
        if (dup) continue;
        bucket.push_back((int)uniq.size());
        uniq.push_back(std::move(cell));
    }
    return uniq;
}

static vector<PolyCell> pruneContainedCells(vector<PolyCell> cells) {
    vector<int> ord(cells.size());
    std::iota(ord.begin(), ord.end(), 0);
    std::sort(ord.begin(), ord.end(), [&](int i, int j) {
        if (fast_abs(cells[i].area - cells[j].area) > sep_eps) return cells[i].area > cells[j].area;
        return cells[i].p.size() > cells[j].p.size();
    });

    vector<PolyCell> keep;
    keep.reserve(cells.size());
    for (int id : ord) {
        bool contained = false;
        for (const auto& big : keep) {
            if (big.area + sep_eps < cells[id].area) continue;
            if (!boxContains(big.box, cells[id].box, bound_eps)) continue;
            if (!cellContainedIn(cells[id], big)) continue;

            if (cellEquivalent(cells[id], big) || cellHasStrictInteriorWitness(cells[id], big)) {
                contained = true;
                break;
            }
        }
        if (!contained) keep.push_back(std::move(cells[id]));
    }
    return keep;
}

struct Segment {
    Pt a;
    Pt b;
    Box box;
    int cellId = -1;
};

struct EdgeInfo {
    Pt a;
    Pt b;
    Pt outward;
    int cellId = -1;
    Box box;
};

static inline void addUniqueParam(vector<ld>& ts, ld t) {
    if (t < -dedup_eps || t > 1 + dedup_eps) return;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    ts.push_back(t);
}

static void segmentIntersectionParams(const Pt& p, const Pt& p2, vector<ld>& tp,
                                      const Pt& q, const Pt& q2, vector<ld>& tq) {
    Pt r = p2 - p;
    Pt s = q2 - q;
    ld rxs = cross(r, s);
    Pt qp = q - p;
    ld qpxr = cross(qp, r);

    if (fast_abs(rxs) <= dedup_eps && fast_abs(qpxr) <= bound_eps) {
        ld rr = norm2(r);
        ld ss = norm2(s);
        if (rr <= dedup_eps || ss <= dedup_eps) return;

        ld t0 = dot(q - p, r) / rr;
        ld t1 = dot(q2 - p, r) / rr;
        if (t0 > t1) std::swap(t0, t1);
        ld lt = std::max<ld>(0, t0);
        ld rt = std::min<ld>(1, t1);
        if (lt <= rt + dedup_eps) {
            addUniqueParam(tp, lt);
            addUniqueParam(tp, rt);
        }

        ld u0 = dot(p - q, s) / ss;
        ld u1 = dot(p2 - q, s) / ss;
        if (u0 > u1) std::swap(u0, u1);
        ld lu = std::max<ld>(0, u0);
        ld ru = std::min<ld>(1, u1);
        if (lu <= ru + dedup_eps) {
            addUniqueParam(tq, lu);
            addUniqueParam(tq, ru);
        }
        return;
    }

    if (fast_abs(rxs) <= dedup_eps) return;

    ld t = cross(qp, s) / rxs;
    ld u = cross(qp, r) / rxs;
    if (t >= -dedup_eps && t <= 1 + dedup_eps && u >= -dedup_eps && u <= 1 + dedup_eps) {
        addUniqueParam(tp, t);
        addUniqueParam(tq, u);
    }
}

struct UniformGrid {
    int nx = 0;
    int ny = 0;
    ld minx = 0;
    ld miny = 0;
    ld dx = 1;
    ld dy = 1;
    vector<int> head;
    vector<int> next_node;
    vector<int> val;
    bool ready = false;

    inline int id(int ix, int iy) const { return iy * nx + ix; }

    void init(const Box& b, int targetBins) {
        ld w = std::max<ld>(1e-6, b.maxx - b.minx);
        ld h = std::max<ld>(1e-6, b.maxy - b.miny);
        ld ratio = std::sqrt(w / h);
        nx = std::max(1, (int)std::round(std::sqrt((ld)targetBins) * ratio));
        ny = std::max(1, (int)std::round((ld)targetBins / nx));
        if (nx * ny < targetBins) ny = std::max(1, targetBins / nx + 1);

        minx = b.minx;
        miny = b.miny;
        dx = w / nx;
        dy = h / ny;

        head.assign(nx * ny, -1);
        next_node.clear();
        val.clear();
        next_node.reserve(targetBins * 6 + 8);
        val.reserve(targetBins * 6 + 8);
        ready = true;
    }

    inline int clampX(ld x) const {
        int ix = (int)((x - minx) / dx);
        if (ix < 0) ix = 0;
        if (ix >= nx) ix = nx - 1;
        return ix;
    }

    inline int clampY(ld y) const {
        int iy = (int)((y - miny) / dy);
        if (iy < 0) iy = 0;
        if (iy >= ny) iy = ny - 1;
        return iy;
    }

    void addBox(const Box& b, int idx) {
        if (!ready) return;
        int x0 = clampX(b.minx);
        int x1 = clampX(b.maxx);
        int y0 = clampY(b.miny);
        int y1 = clampY(b.maxy);
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                int bid = id(x, y);
                val.push_back(idx);
                next_node.push_back(head[bid]);
                head[bid] = (int)val.size() - 1;
            }
        }
    }
};

struct BucketGrid {
    int nx = 0;
    int ny = 0;
    ld minx = 0;
    ld miny = 0;
    ld dx = 1;
    ld dy = 1;
    vector<vector<int>> buckets;

    void init(const Box& b, int targetBins) {
        ld w = std::max<ld>(1e-6, b.maxx - b.minx);
        ld h = std::max<ld>(1e-6, b.maxy - b.miny);
        ld ratio = std::sqrt(w / h);
        nx = std::max(1, (int)std::round(std::sqrt((ld)targetBins) * ratio));
        ny = std::max(1, (int)std::round((ld)targetBins / nx));
        if (nx * ny < targetBins) ny = std::max(1, targetBins / nx + 1);

        minx = b.minx;
        miny = b.miny;
        dx = w / nx;
        dy = h / ny;
        buckets.assign(nx * ny, {});
    }

    inline int clampX(ld x) const {
        int ix = (int)((x - minx) / dx);
        if (ix < 0) ix = 0;
        if (ix >= nx) ix = nx - 1;
        return ix;
    }

    inline int clampY(ld y) const {
        int iy = (int)((y - miny) / dy);
        if (iy < 0) iy = 0;
        if (iy >= ny) iy = ny - 1;
        return iy;
    }

    inline int id(int ix, int iy) const { return iy * nx + ix; }

    int addBox(const Box& b, int idx) {
        int x0 = clampX(b.minx);
        int x1 = clampX(b.maxx);
        int y0 = clampY(b.miny);
        int y1 = clampY(b.maxy);
        int refs = 0;
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                buckets[id(x, y)].push_back(idx);
                ++refs;
            }
        }
        return refs;
    }
};

struct ConvexSolver {
    struct AxisData {
        Pt axis;
        ld amin = 0;
        ld amax = 0;
        ld bmin0 = 0;
        ld bmax0 = 0;
    };

    vector<AxisData> axes;
    Box boxA;
    Box boxB0;

    static Pt normalize(const Pt& v) {
        ld len = std::sqrt(std::max<ld>(0, norm2(v)));
        if (len <= dedup_eps) return {0, 0};
        return v / len;
    }

    static std::pair<ld, ld> project(const vector<Pt>& poly, const Pt& axis) {
        ld mn = dot(poly[0], axis);
        ld mx = mn;
        for (size_t i = 1; i < poly.size(); ++i) {
            ld t = dot(poly[i], axis);
            if (t < mn) mn = t;
            if (t > mx) mx = t;
        }
        return {mn, mx};
    }

    void build(const vector<Pt>& A, const vector<Pt>& B) {
        boxA = boxOf(A);
        boxB0 = boxOf(B);

        vector<Pt> candAxes;
        candAxes.reserve(A.size() + B.size());

        auto addAxes = [&](const vector<Pt>& poly) {
            int n = (int)poly.size();
            for (int i = 0; i < n; ++i) {
                Pt e = poly[(i + 1) % n] - poly[i];
                Pt ax = normalize({-e.y, e.x});
                if (norm2(ax) <= dedup_eps) continue;
                bool dup = false;
                for (const auto& ex : candAxes) {
                    if (fast_abs(cross(ex, ax)) <= dedup_eps && dot(ex, ax) > 0) {
                        dup = true;
                        break;
                    }
                }
                if (!dup) candAxes.push_back(ax);
            }
        };

        addAxes(A);
        addAxes(B);

        axes.clear();
        axes.reserve(candAxes.size());
        for (const auto& ax : candAxes) {
            auto pa = project(A, ax);
            auto pb = project(B, ax);
            axes.push_back({ax, pa.first, pa.second, pb.first, pb.second});
        }
    }

    Pt solve(const Pt& shift) const {
        if (boxA.maxx <= boxB0.minx + shift.x + sep_eps || boxB0.maxx + shift.x <= boxA.minx + sep_eps ||
            boxA.maxy <= boxB0.miny + shift.y + sep_eps || boxB0.maxy + shift.y <= boxA.miny + sep_eps) {
            return {0, 0};
        }

        ld bestOverlap = std::numeric_limits<ld>::infinity();
        Pt bestVector{0, 0};

        for (const auto& ad : axes) {
            ld ofs = dot(shift, ad.axis);
            ld bmin = ad.bmin0 + ofs;
            ld bmax = ad.bmax0 + ofs;

            ld overlapRight = ad.amax - bmin;
            ld overlapLeft = bmax - ad.amin;

            if (overlapRight <= sep_eps || overlapLeft <= sep_eps) return {0, 0};

            if (overlapRight < overlapLeft) {
                if (overlapRight < bestOverlap) {
                    bestOverlap = overlapRight;
                    bestVector = ad.axis * overlapRight;
                }
            } else {
                if (overlapLeft < bestOverlap) {
                    bestOverlap = overlapLeft;
                    bestVector = ad.axis * (-overlapLeft);
                }
            }
        }

        if (fast_abs(bestVector.x) < 5e-13) bestVector.x = 0;
        if (fast_abs(bestVector.y) < 5e-13) bestVector.y = 0;
        return bestVector;
    }
};

struct GeneralSolver {
    vector<PolyCell> cells;
    vector<Segment> boundary;
    Box unionBox;
    UniformGrid cellGrid;
    mutable vector<int> stampCell;
    mutable int curStampCell = 1;

    struct BVHNode {
        Box box;
        int l = -1;
        int r = -1;
        int start = 0;
        int cnt = 0; // leaf iff cnt > 0
    };

    vector<int> segOrd;
    vector<BVHNode> segTree;
    int segRoot = -1;

    int pointInUnion(const Pt& q, ld eps = bound_eps) const {
        if (cells.empty()) return 0;
        if (!unionBox.contains(q, eps)) return 0;
        bool on = false;

        ++curStampCell;
        if (curStampCell == std::numeric_limits<int>::max()) {
            std::fill(stampCell.begin(), stampCell.end(), 0);
            curStampCell = 1;
        }

        if (cellGrid.ready) {
            int ix = cellGrid.clampX(q.x);
            int iy = cellGrid.clampY(q.y);
            for (int ptr = cellGrid.head[cellGrid.id(ix, iy)]; ptr != -1; ptr = cellGrid.next_node[ptr]) {
                int id = cellGrid.val[ptr];
                if (stampCell[id] == curStampCell) continue;
                stampCell[id] = curStampCell;
                int st = pointInConvexRobust(cells[id], q, eps);
                if (st == 2) return 2;
                if (st == 1) on = true;
            }
            return on ? 1 : 0;
        }

        for (const auto& c : cells) {
            int st = pointInConvexRobust(c, q, eps);
            if (st == 2) return 2;
            if (st == 1) on = true;
        }
        return on ? 1 : 0;
    }

    int pointInUnionExcept(const Pt& q, int skipCell, ld eps = bound_eps) const {
        if (cells.empty()) return 0;
        if (!unionBox.contains(q, eps)) return 0;
        bool on = false;

        ++curStampCell;
        if (curStampCell == std::numeric_limits<int>::max()) {
            std::fill(stampCell.begin(), stampCell.end(), 0);
            curStampCell = 1;
        }

        if (cellGrid.ready) {
            int ix = cellGrid.clampX(q.x);
            int iy = cellGrid.clampY(q.y);
            for (int ptr = cellGrid.head[cellGrid.id(ix, iy)]; ptr != -1; ptr = cellGrid.next_node[ptr]) {
                int id = cellGrid.val[ptr];
                if (id == skipCell) continue;
                if (stampCell[id] == curStampCell) continue;
                stampCell[id] = curStampCell;
                int st = pointInConvexRobust(cells[id], q, eps);
                if (st == 2) return 2;
                if (st == 1) on = true;
            }
            return on ? 1 : 0;
        }

        for (int id = 0; id < (int)cells.size(); ++id) {
            if (id == skipCell) continue;
            int st = pointInConvexRobust(cells[id], q, eps);
            if (st == 2) return 2;
            if (st == 1) on = true;
        }
        return on ? 1 : 0;
    }

    static Pt nearestPointOnSegment(const Pt& p, const Pt& a, const Pt& b) {
        Pt ab = b - a;
        ld len2 = norm2(ab);
        if (len2 <= dedup_eps) return a;
        ld t = dot(p - a, ab) / len2;
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        return a + ab * t;
    }

    static ld rectMinDist2(const Pt& q, const Box& b) {
        ld dx = 0;
        ld dy = 0;
        if (q.x < b.minx) dx = b.minx - q.x;
        else if (q.x > b.maxx) dx = q.x - b.maxx;
        if (q.y < b.miny) dy = b.miny - q.y;
        else if (q.y > b.maxy) dy = q.y - b.maxy;
        return dx * dx + dy * dy;
    }

    ld probeDelta(const Pt& v) const {
        ld diag = std::hypot(unionBox.maxx - unionBox.minx, unionBox.maxy - unionBox.miny);
        ld len = std::sqrt(std::max<ld>(0, norm2(v)));
        ld delta = std::max<ld>(1e-9, diag * 1e-8);
        if (len > dedup_eps) delta = std::min(delta, len * 0.25);
        return std::min<ld>(1e-5, std::max<ld>(1e-10, delta));
    }

    bool isValidBoundaryVector(const Pt& q, const Pt& v) const {
        ld len2 = norm2(v);
        if (len2 <= dedup_eps) return false;

        Pt target = q + v;
        if (pointInUnion(target, bound_eps) == 2) return false;

        ld len = std::sqrt(std::max<ld>(0, len2));
        if (len <= dedup_eps) return false;
        Pt dir = v / len;

        bool boundarySeen = pointInUnion(target, bound_eps * 4) == 1;
        for (ld mul : {1.0, 4.0}) {
            ld delta = std::min(len * 0.5, probeDelta(v) * mul);
            if (delta <= dedup_eps) continue;

            Pt before = target - dir * delta;
            Pt after = target + dir * delta;
            int beforeState = pointInUnion(before, bound_eps);
            int afterState = pointInUnion(after, bound_eps);
            if (beforeState == 2 && afterState != 2) return true;
            if (beforeState == 2 && pointInUnion(target, bound_eps * 8) != 2) boundarySeen = true;
        }
        return boundarySeen;
    }

    Pt fallbackBoundaryVector(const Pt& q, const Pt& seed) const {
        ld best = std::numeric_limits<ld>::infinity();
        Pt bestVec = seed;
        if (isValidBoundaryVector(q, seed)) best = norm2(seed);

        vector<std::pair<ld, int>> nearestSegs;
        nearestSegs.reserve(4);
        auto insertNearest = [&](ld d2, int idx) {
            nearestSegs.push_back({d2, idx});
            std::sort(nearestSegs.begin(), nearestSegs.end(),
                      [](const auto& a, const auto& b) { return a.first < b.first; });
            if (nearestSegs.size() > 4) nearestSegs.pop_back();
        };

        for (int i = 0; i < (int)boundary.size(); ++i) {
            Pt cand = nearestPointOnSegment(q, boundary[i].a, boundary[i].b);
            ld d2 = dist2(q, cand);
            insertNearest(d2, i);
            if (d2 + dedup_eps < best) {
                Pt v = cand - q;
                if (isValidBoundaryVector(q, v)) {
                    best = d2;
                    bestVec = v;
                }
            }
        }

        vector<int> seenCells;
        seenCells.reserve(4);
        for (const auto& [d2, idx] : nearestSegs) {
            (void)d2;
            int cid = boundary[idx].cellId;
            if (cid < 0) continue;
            bool dup = false;
            for (int seen : seenCells) {
                if (seen == cid) {
                    dup = true;
                    break;
                }
            }
            if (dup) continue;
            seenCells.push_back(cid);

            for (const auto& hp : cells[cid].hp) {
                ld d = dot(hp.n, q) - hp.rhs;
                if (d >= -bound_eps) continue;
                Pt v = hp.n * (-d);
                ld v2 = norm2(v);
                if (v2 + dedup_eps >= best) continue;
                if (!isValidBoundaryVector(q, v)) continue;
                best = v2;
                bestVec = v;
            }
        }

        return bestVec;
    }

    vector<Segment> buildBoundarySegments(int* rawEdgeCount = nullptr, bool* usedGridOut = nullptr) const {
        if (cells.empty()) return {};

        vector<EdgeInfo> edges;
        edges.reserve(cells.size() * 5);

        for (int cid = 0; cid < (int)cells.size(); ++cid) {
            int n = (int)cells[cid].p.size();
            for (int i = 0; i < n; ++i) {
                Pt a = cells[cid].p[i];
                Pt b = cells[cid].p[(i + 1) % n];
                Pt e = b - a;
                ld len = std::sqrt(std::max<ld>(0, norm2(e)));
                if (len <= dedup_eps) continue;

                EdgeInfo info;
                info.a = a;
                info.b = b;
                info.outward = {e.y / len, -e.x / len};
                info.cellId = cid;
                info.box.add(a);
                info.box.add(b);
                edges.push_back(info);
            }
        }

        int E = (int)edges.size();
        if (E == 0) return {};
        if (rawEdgeCount) *rawEdgeCount = E;

        vector<vector<ld>> params(E);
        for (int i = 0; i < E; ++i) {
            params[i].push_back(0);
            params[i].push_back(1);
        }

        Box edgeBox;
        for (const auto& edge : edges) edgeBox = mergeBox(edgeBox, edge.box);

        auto processPair = [&](int i, int j) {
            if (edges[i].cellId == edges[j].cellId) return;
            if (!boxOverlap(edges[i].box, edges[j].box, dedup_eps)) return;
            segmentIntersectionParams(edges[i].a, edges[i].b, params[i], edges[j].a, edges[j].b, params[j]);
        };

        bool usedGrid = false;
        int edgeBins = std::max(4, (int)std::sqrt((ld)E) * 2 + 1);
        BucketGrid edgeGrid;
        edgeGrid.init(edgeBox, edgeBins * edgeBins);

        size_t totalRefs = 0;
        for (int i = 0; i < E; ++i) totalRefs += (size_t)edgeGrid.addBox(edges[i].box, i);

        size_t gridRefLimit = std::max<size_t>(50000, (size_t)E * 12);
        if (totalRefs <= gridRefLimit) {
            vector<std::uint64_t> pairKeys;
            size_t pairKeyLimit = std::max<size_t>(120000, (size_t)E * 48);
            bool overflow = false;
            for (const auto& bucket : edgeGrid.buckets) {
                int m = (int)bucket.size();
                for (int ii = 0; ii < m; ++ii) {
                    int i = bucket[ii];
                    for (int jj = ii + 1; jj < m; ++jj) {
                        int j = bucket[jj];
                        int a = std::min(i, j);
                        int b = std::max(i, j);
                        pairKeys.push_back((std::uint64_t)(std::uint32_t)a << 32 | (std::uint32_t)b);
                        if (pairKeys.size() > pairKeyLimit) {
                            overflow = true;
                            break;
                        }
                    }
                    if (overflow) break;
                }
                if (overflow) break;
            }

            if (!overflow) {
                std::sort(pairKeys.begin(), pairKeys.end());
                pairKeys.erase(std::unique(pairKeys.begin(), pairKeys.end()), pairKeys.end());
                for (std::uint64_t key : pairKeys) {
                    int i = (int)(key >> 32);
                    int j = (int)(key & 0xffffffffu);
                    processPair(i, j);
                }
                usedGrid = true;
            }
        }
        if (usedGridOut) *usedGridOut = usedGrid;

        if (!usedGrid) {
            vector<int> ord(E);
            std::iota(ord.begin(), ord.end(), 0);
            std::sort(ord.begin(), ord.end(), [&](int i, int j) {
                if (fast_abs(edges[i].box.minx - edges[j].box.minx) > dedup_eps) {
                    return edges[i].box.minx < edges[j].box.minx;
                }
                return edges[i].box.miny < edges[j].box.miny;
            });

            for (int ii = 0; ii < E; ++ii) {
                int i = ord[ii];
                for (int jj = ii + 1; jj < E; ++jj) {
                    int j = ord[jj];
                    if (edges[j].box.minx > edges[i].box.maxx + dedup_eps) break;
                    processPair(i, j);
                }
            }
        }

        vector<Segment> out;
        out.reserve(E * 2);

        ld diag = std::hypot(unionBox.maxx - unionBox.minx, unionBox.maxy - unionBox.miny);
        ld delta = std::min<ld>(1e-5, std::max<ld>(1e-8, diag * 1e-8));

        for (int i = 0; i < E; ++i) {
            auto& ts = params[i];
            std::sort(ts.begin(), ts.end());

            vector<ld> us;
            us.reserve(ts.size());
            for (ld t : ts) {
                if (us.empty() || fast_abs(t - us.back()) > dedup_eps) us.push_back(t);
            }

            Pt dir = edges[i].b - edges[i].a;
            for (int k = 0; k + 1 < (int)us.size(); ++k) {
                ld l = us[k];
                ld r = us[k + 1];
                if (r - l <= dedup_eps) continue;

                Pt s = edges[i].a + dir * l;
                Pt t = edges[i].a + dir * r;
                Pt mid = (s + t) * 0.5;

                int midState = pointInUnion(mid, bound_eps);
                if (midState != 1) continue;

                int midOtherState = pointInUnionExcept(mid, edges[i].cellId, bound_eps);
                if (midOtherState == 2) continue;

                Pt inward = mid - edges[i].outward * delta;
                if (pointInConvexRobust(cells[edges[i].cellId], inward, bound_eps) != 2) continue;
                if (pointInUnion(inward, bound_eps) != 2) continue;

                Pt outward = mid + edges[i].outward * delta;
                if (pointInUnion(outward, bound_eps) != 0) continue;

                Segment seg;
                seg.a = s;
                seg.b = t;
                seg.box.add(s);
                seg.box.add(t);
                seg.cellId = edges[i].cellId;
                out.push_back(seg);
            }
        }

        return out;
    }

    int buildSegBVH(int l, int r) {
        int id = (int)segTree.size();
        segTree.push_back({});

        if (r - l <= 8) {
            Box b;
            for (int i = l; i < r; ++i) {
                const Segment& s = boundary[segOrd[i]];
                b.add(s.a);
                b.add(s.b);
            }
            segTree[id].box = b;
            segTree[id].start = l;
            segTree[id].cnt = r - l;
            return id;
        }

        Box whole;
        for (int i = l; i < r; ++i) {
            const Segment& s = boundary[segOrd[i]];
            whole.add(s.a);
            whole.add(s.b);
        }

        bool splitX = (whole.maxx - whole.minx) >= (whole.maxy - whole.miny);
        int m = (l + r) >> 1;

        std::nth_element(segOrd.begin() + l, segOrd.begin() + m, segOrd.begin() + r, [&](int i, int j) {
            ld ci = splitX ? (boundary[i].a.x + boundary[i].b.x) : (boundary[i].a.y + boundary[i].b.y);
            ld cj = splitX ? (boundary[j].a.x + boundary[j].b.x) : (boundary[j].a.y + boundary[j].b.y);
            if (fast_abs(ci - cj) > dedup_eps) return ci < cj;
            ld di = splitX ? (boundary[i].a.y + boundary[i].b.y) : (boundary[i].a.x + boundary[i].b.x);
            ld dj = splitX ? (boundary[j].a.y + boundary[j].b.y) : (boundary[j].a.x + boundary[j].b.x);
            return di < dj;
        });

        int L = buildSegBVH(l, m);
        int R = buildSegBVH(m, r);
        segTree[id].l = L;
        segTree[id].r = R;
        segTree[id].box = mergeBox(segTree[L].box, segTree[R].box);
        return id;
    }

    void buildSegBVHIndex() {
        segOrd.resize(boundary.size());
        std::iota(segOrd.begin(), segOrd.end(), 0);
        segTree.clear();
        segTree.reserve(boundary.size() * 2 + 1);
        segRoot = boundary.empty() ? -1 : buildSegBVH(0, (int)boundary.size());
    }

    void nearestBoundaryDfs(int u, const Pt& q, ld& best, Pt& bestp) const {
        const BVHNode& nd = segTree[u];
        if (rectMinDist2(q, nd.box) > best + 1e-18) return;

        if (nd.cnt > 0) {
            for (int i = 0; i < nd.cnt; ++i) {
                const Segment& s = boundary[segOrd[nd.start + i]];
                Pt cand = nearestPointOnSegment(q, s.a, s.b);
                ld d2 = dist2(q, cand);
                if (d2 < best) {
                    best = d2;
                    bestp = cand;
                }
            }
            return;
        }

        ld dl = rectMinDist2(q, segTree[nd.l].box);
        ld dr = rectMinDist2(q, segTree[nd.r].box);

        if (dl < dr) {
            nearestBoundaryDfs(nd.l, q, best, bestp);
            if (dr <= best + 1e-18) nearestBoundaryDfs(nd.r, q, best, bestp);
        } else {
            nearestBoundaryDfs(nd.r, q, best, bestp);
            if (dl <= best + 1e-18) nearestBoundaryDfs(nd.l, q, best, bestp);
        }
    }

    Pt nearestBoundaryVector(const Pt& q) const {
        ld best = std::numeric_limits<ld>::infinity();
        Pt bestp{0, 0};

        if (segRoot != -1) {
            nearestBoundaryDfs(segRoot, q, best, bestp);
        } else {
            for (const auto& seg : boundary) {
                Pt cand = nearestPointOnSegment(q, seg.a, seg.b);
                ld d2 = dist2(q, cand);
                if (d2 < best) {
                    best = d2;
                    bestp = cand;
                }
            }
        }

        return bestp - q;
    }

    void build(const vector<Pt>& A, const vector<Pt>& B) {
        auto totalStart = SteadyClock::now();
        auto stageStart = totalStart;

        auto partsA = decomposeToConvexParts(A);
        auto partsB = decomposeToConvexParts(B);
        double decomposeMs = elapsedMs(stageStart);

        stageStart = SteadyClock::now();

        vector<PolyCell> raw;
        raw.reserve(partsA.size() * partsB.size());
        for (const auto& pa : partsA) {
            for (const auto& pb : partsB) {
                PolyCell cell = convexPairMinkowskiCell(pa, pb);
                if (cell.p.size() >= 3 && cell.area > sep_eps) raw.push_back(std::move(cell));
            }
        }
        double rawCellsMs = elapsedMs(stageStart);

        stageStart = SteadyClock::now();
        raw = dedupExactCells(std::move(raw));
        int dedupCount = (int)raw.size();
        cells = pruneContainedCells(std::move(raw));
        double pruneMs = elapsedMs(stageStart);

        unionBox = Box();
        for (const auto& c : cells) {
            unionBox.add({c.box.minx, c.box.miny});
            unionBox.add({c.box.maxx, c.box.maxy});
        }
        if (cells.empty()) {
            unionBox.minx = unionBox.miny = unionBox.maxx = unionBox.maxy = 0;
        }

        int cellTargetBins = std::max(4, (int)std::sqrt((ld)cells.size()) * 2 + 1);
        cellGrid.init(unionBox, cellTargetBins * cellTargetBins);
        for (int i = 0; i < (int)cells.size(); ++i) cellGrid.addBox(cells[i].box, i);
        stampCell.assign(cells.size(), 0);

        stageStart = SteadyClock::now();
        int rawEdgeCount = 0;
        bool usedGrid = false;
        boundary = buildBoundarySegments(&rawEdgeCount, &usedGrid);
        buildSegBVHIndex();
        double boundaryMs = elapsedMs(stageStart);

        if (localProfileEnabled()) {
            std::cerr << "[profile] general.build "
                      << "partsA=" << partsA.size() << ' '
                      << "partsB=" << partsB.size() << ' '
                      << "pairCells=" << (partsA.size() * partsB.size()) << ' '
                      << "dedupCells=" << dedupCount << ' '
                      << "finalCells=" << cells.size() << ' '
                      << "rawEdges=" << rawEdgeCount << ' '
                      << "boundarySegs=" << boundary.size() << ' '
                      << "bvhNodes=" << segTree.size() << ' '
                      << "edgeGrid=" << (usedGrid ? 1 : 0) << ' '
                      << "decompose_ms=" << decomposeMs << ' '
                      << "cells_ms=" << rawCellsMs << ' '
                      << "prune_ms=" << pruneMs << ' '
                      << "boundary_ms=" << boundaryMs << ' '
                      << "total_ms=" << elapsedMs(totalStart) << '\n';
        }
    }

    Pt solve(const Pt& q) const {
        if (pointInUnion(q, bound_eps) != 2) return {0, 0};
        Pt ans = nearestBoundaryVector(q);
        Pt target = q + ans;
        int targetState = pointInUnion(target, bound_eps);
        bool suspicious = (targetState == 2);
        if (!suspicious && targetState == 0) {
            if (pointInUnion(target, bound_eps * 8) == 0) suspicious = true;
        }
        if (suspicious) ans = fallbackBoundaryVector(q, ans);
        if (fast_abs(ans.x) < 5e-13) ans.x = 0;
        if (fast_abs(ans.y) < 5e-13) ans.y = 0;
        return ans;
    }
};

struct Solver {
    bool convexMode = false;
    ConvexSolver convex;
    GeneralSolver general;

    void build(vector<Pt> A, vector<Pt> B) {
        auto totalStart = SteadyClock::now();

        // Stage 1: cleanup and orientation.
        A = cleanPolygon(A);
        B = cleanPolygon(B);

        if (polygonArea2(A) < 0) std::reverse(A.begin(), A.end());
        if (polygonArea2(B) < 0) std::reverse(B.begin(), B.end());

        // Stage 2: choose query pipeline.
        convexMode = !localForceGeneralEnabled() && isConvexCCW(A) && isConvexCCW(B);

        // Stage 3: preprocess query structures.
        if (convexMode) convex.build(A, B);
        else general.build(A, B);

        if (localProfileEnabled()) {
            std::cerr << "[profile] solver.build "
                      << "mode=" << (convexMode ? "convex" : "general") << ' '
                      << "vertsA=" << A.size() << ' '
                      << "vertsB=" << B.size() << ' '
                      << "total_ms=" << elapsedMs(totalStart) << '\n';
        }
    }

    Pt solve(const Pt& q) const {
        return convexMode ? convex.solve(q) : general.solve(q);
    }
};

int main() {
    std::ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n1 = 0;
    int n2 = 0;
    if (!(cin >> n1 >> n2)) return 0;

    vector<Pt> A(n1), B(n2);
    for (int i = 0; i < n1; ++i) cin >> A[i].x >> A[i].y;
    for (int i = 0; i < n2; ++i) cin >> B[i].x >> B[i].y;

    string tok;
    if (!(cin >> tok)) return 0;

    bool interactive = false;
    int m = 0;
    Solver solver;

    if (tok == "OK") {
        interactive = true;
        solver.build(A, B);
        cout << "OK\n";
        cout.flush();
        if (!(cin >> m)) return 0;
    } else {
        try {
            m = std::stoi(tok);
        } catch (...) {
            return 0;
        }
        solver.build(A, B);
    }

    vector<Pt> queries(m);
    for (int i = 0; i < m; ++i) cin >> queries[i].x >> queries[i].y;

    if (interactive) {
        string ok2;
        if (!(cin >> ok2) || ok2 != "OK") return 0;
    }

    std::ostringstream out;
    out.setf(std::ios::fixed);
    out << m << '\n';
    out << setprecision(5);

    auto queryStart = SteadyClock::now();
    for (int i = 0; i < m; ++i) {
        Pt ans = solver.solve(queries[i]);
        out << ans.x << ' ' << ans.y << '\n';
    }
    double queryMs = elapsedMs(queryStart);
    out << "OK\n";

    cout << out.str();
    if (interactive) cout.flush();
    if (localProfileEnabled()) {
        std::cerr << "[profile] queries "
                  << "count=" << m << ' '
                  << "total_ms=" << queryMs << ' '
                  << "avg_us=" << (m == 0 ? 0.0 : queryMs * 1000.0 / m) << '\n';
    }
    return 0;
}
