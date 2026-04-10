#pragma GCC optimize("O3,unroll-loops")

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <queue>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using std::array;
using std::cin;
using std::cout;
using std::size_t;
using std::string;
using std::vector;

using ld = double;

// Epsilon roles:
// - dedup_eps: point/parameter deduplication and canonicalization.
// - sep_eps: separation / touching decisions.
// - bound_eps: boundary classification against convex cells / union.
static constexpr ld dedup_eps = 1e-12;
static constexpr ld sep_eps = 1e-10;
static constexpr ld bound_eps = 5e-10;
static constexpr ld output_component_bias = 1e-5;

static inline ld fast_abs(ld x) { return x < 0 ? -x : x; }

struct FastCharInput {
    int c = ' ';

    inline int nextChar() {
#ifdef _WIN32
        return std::getchar();
#else
        return getchar_unlocked();
#endif
    }

    inline bool skipBlanks() {
        while (c != EOF && c <= ' ') c = nextChar();
        return c != EOF;
    }

    bool readInt(int& out) {
        if (!skipBlanks()) return false;
        int sign = 1;
        if (c == '-') {
            sign = -1;
            c = nextChar();
        }
        int val = 0;
        while (c >= '0' && c <= '9') {
            val = val * 10 + (c - '0');
            c = nextChar();
        }
        out = val * sign;
        return true;
    }

    bool readToken(string& out) {
        if (!skipBlanks()) return false;
        out.clear();
        while (c != EOF && c > ' ') {
            out.push_back((char)c);
            c = nextChar();
        }
        return true;
    }

    bool readDouble(ld& out) {
        if (!skipBlanks()) return false;
        int sign = 1;
        if (c == '-') {
            sign = -1;
            c = nextChar();
        } else if (c == '+') {
            c = nextChar();
        }

        ld val = 0;
        while (c >= '0' && c <= '9') {
            val = val * 10 + (c - '0');
            c = nextChar();
        }

        if (c == '.') {
            c = nextChar();
            ld base = 0.1;
            while (c >= '0' && c <= '9') {
                val += (c - '0') * base;
                base *= 0.1;
                c = nextChar();
            }
        }

        if (c == 'e' || c == 'E') {
            c = nextChar();
            int expSign = 1;
            if (c == '-') {
                expSign = -1;
                c = nextChar();
            } else if (c == '+') {
                c = nextChar();
            }
            int expVal = 0;
            while (c >= '0' && c <= '9') {
                expVal = expVal * 10 + (c - '0');
                c = nextChar();
            }
            val *= std::pow((ld)10, expSign * expVal);
        }

        out = sign * val;
        return true;
    }
};

static inline const char* digitPairs() {
    static char tbl[200];
    static bool init = []() {
        for (int i = 0; i < 100; ++i) {
            tbl[i * 2] = char('0' + i / 10);
            tbl[i * 2 + 1] = char('0' + i % 10);
        }
        return true;
    }();
    (void)init;
    return tbl;
}

static inline void appendFixed5(string& out, ld v) {
    long long scaled = (long long)std::llround(v * 100000.0);
    unsigned long long u = (unsigned long long)scaled;
    if (scaled < 0) {
        out.push_back('-');
        u = (unsigned long long)(-scaled);
    }

    unsigned long long ip = u / 100000ULL;
    unsigned int fp = (unsigned int)(u - ip * 100000ULL);
    char digits[32];
    auto res = std::to_chars(digits, digits + sizeof(digits), ip);
    out.append(digits, (size_t)(res.ptr - digits));
    out.push_back('.');
    const char* tbl = digitPairs();
    unsigned int hi = fp / 1000U;
    unsigned int mid = (fp / 10U) % 100U;
    out.push_back(tbl[hi * 2]);
    out.push_back(tbl[hi * 2 + 1]);
    out.push_back(tbl[mid * 2]);
    out.push_back(tbl[mid * 2 + 1]);
    out.push_back(char('0' + (fp % 10U)));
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

static inline Pt stabilizeAnswer(Pt ans) {
    if (ans.x > 0) ans.x += output_component_bias;
    else if (ans.x < 0) ans.x -= output_component_bias;
    if (ans.y > 0) ans.y += output_component_bias;
    else if (ans.y < 0) ans.y -= output_component_bias;
    return ans;
}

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
    vector<char> alive(n, 1), reflex(n, 0);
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

    for (int i = 0; i < n; ++i) refreshReflex(i);

    int aliveCount = n;
    int guard = 0;
    int cursor = 0;
    tris.reserve(n - 2);

    while (aliveCount > 3 && guard < n * n * 6) {
        bool cut = false;
        int start = cursor;
        for (int step = 0; step < n; ++step) {
            int i = (start + step) % n;
            if (!alive[i]) continue;
            if (!isEar(i)) continue;

            int ip = prv[i];
            int in = nxt[i];
            tris.push_back({poly[ip], poly[i], poly[in]});

            alive[i] = 0;
            nxt[ip] = in;
            prv[in] = ip;
            --aliveCount;

            refreshReflex(ip);
            refreshReflex(in);
            cursor = in;
            cut = true;
            break;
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

struct VertexKey {
    long long x = 0;
    long long y = 0;

    bool operator==(const VertexKey& o) const { return x == o.x && y == o.y; }
    bool operator<(const VertexKey& o) const { return x != o.x ? x < o.x : y < o.y; }
};

struct VertexKeyHash {
    std::size_t operator()(const VertexKey& v) const noexcept {
        std::size_t h = (std::size_t)(std::uint64_t)v.x;
        h ^= (std::size_t)(std::uint64_t)v.y + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
        return h;
    }
};

struct EdgeKey {
    VertexKey a;
    VertexKey b;

    bool operator==(const EdgeKey& o) const { return a == o.a && b == o.b; }
};

struct EdgeKeyHash {
    std::size_t operator()(const EdgeKey& e) const noexcept {
        std::size_t h = VertexKeyHash{}(e.a);
        h ^= VertexKeyHash{}(e.b) + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
        return h;
    }
};

static inline VertexKey buildVertexKey(const Pt& p) {
    static constexpr ld vertexKeyStep = 1e-10;
    return {std::llround(p.x / vertexKeyStep), std::llround(p.y / vertexKeyStep)};
}

static inline EdgeKey buildEdgeKey(const Pt& a, const Pt& b) {
    VertexKey ka = buildVertexKey(a);
    VertexKey kb = buildVertexKey(b);
    if (kb < ka) std::swap(ka, kb);
    return {ka, kb};
}

static bool tryMergeConvexParts(const vector<Pt>& a, const vector<Pt>& b, ld areaA, ld areaB, vector<Pt>& merged) {
    vector<Pt> pts;
    pts.reserve(a.size() + b.size());
    pts.insert(pts.end(), a.begin(), a.end());
    pts.insert(pts.end(), b.begin(), b.end());

    vector<Pt> hull = convexHull(std::move(pts));
    if (hull.size() < 3) return false;

    ld areaHull = fast_abs(polygonArea2(hull)) * 0.5;
    ld areaSum = areaA + areaB;
    ld areaTol = 1e-9 * std::max<ld>(1.0, areaSum);
    if (fast_abs(areaHull - areaSum) > areaTol) return false;

    rotateToCanonicalStart(hull);
    merged = std::move(hull);
    return true;
}

static vector<vector<Pt>> buildConvexParts(const vector<Pt>& poly) {
    if (isConvexCCW(poly)) return {poly};
    auto tris = triangulateEarClipping(poly);
    vector<vector<Pt>> parts;
    parts.reserve(tris.size());
    for (const auto& tri : tris) parts.push_back(triangleToPolygon(tri));
    if (parts.size() <= 1) return parts;

    int n = (int)parts.size();
    vector<ld> area(n, 0);
    vector<char> alive(n, 1);
    vector<vector<int>> nbrs(n);
    for (int i = 0; i < n; ++i) area[i] = fast_abs(polygonArea2(parts[i])) * 0.5;

    std::unordered_map<EdgeKey, int, EdgeKeyHash> edgeOwner;
    edgeOwner.reserve((size_t)n * 8 + 1);
    for (int i = 0; i < n; ++i) {
        int m = (int)parts[i].size();
        for (int j = 0; j < m; ++j) {
            EdgeKey key = buildEdgeKey(parts[i][j], parts[i][(j + 1) % m]);
            auto it = edgeOwner.find(key);
            if (it == edgeOwner.end()) {
                edgeOwner.emplace(key, i);
            } else {
                int u = it->second;
                nbrs[i].push_back(u);
                nbrs[u].push_back(i);
            }
        }
    }

    auto normalizeNbrs = [&](int id) {
        auto& v = nbrs[id];
        v.erase(std::remove_if(v.begin(), v.end(), [&](int x) { return x == id || !alive[x]; }), v.end());
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
    };
    for (int i = 0; i < n; ++i) normalizeNbrs(i);

    bool changed = true;
    while (changed) {
        changed = false;
        for (int i = 0; i < n && !changed; ++i) {
            if (!alive[i]) continue;
            normalizeNbrs(i);
            vector<int> currentNbrs = nbrs[i];
            for (int j : currentNbrs) {
                if (!alive[j] || i == j) continue;

                vector<Pt> merged;
                if (!tryMergeConvexParts(parts[i], parts[j], area[i], area[j], merged)) continue;

                vector<int> mergedNbrs = nbrs[i];
                mergedNbrs.insert(mergedNbrs.end(), nbrs[j].begin(), nbrs[j].end());

                parts[i] = std::move(merged);
                area[i] = fast_abs(polygonArea2(parts[i])) * 0.5;
                alive[j] = 0;

                for (int u : mergedNbrs) {
                    if (!alive[u] || u == i || u == j) continue;
                    auto& adj = nbrs[u];
                    for (int& x : adj) {
                        if (x == j) x = i;
                    }
                    normalizeNbrs(u);
                }

                nbrs[i] = std::move(mergedNbrs);
                normalizeNbrs(i);
                changed = true;
                break;
            }
        }
    }

    vector<vector<Pt>> mergedParts;
    mergedParts.reserve(parts.size());
    for (int i = 0; i < n; ++i) {
        if (alive[i]) mergedParts.push_back(std::move(parts[i]));
    }
    return mergedParts;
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

static PolyCell triMinkowskiCell(const array<Pt, 3>& ta, const array<Pt, 3>& tb) {
    vector<Pt> pts;
    pts.reserve(9);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) pts.push_back(ta[i] - tb[j]);
    }

    vector<Pt> hull = convexHull(pts);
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

static PolyCell convexPairMinkowskiCell(const vector<Pt>& pa, const vector<Pt>& pb) {
    vector<Pt> pts;
    pts.reserve(pa.size() * pb.size());
    for (const auto& a : pa) {
        for (const auto& b : pb) pts.push_back(a - b);
    }

    vector<Pt> hull = convexHull(pts);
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

static bool cellHasStrictSampleInside(const PolyCell& small, const PolyCell& large) {
    for (const auto& v : small.p) {
        if (pointInConvexRobust(large, v, bound_eps * 0.5) == 2) return true;
    }
    Pt centroid{0, 0};
    for (const auto& v : small.p) centroid = centroid + v;
    centroid = centroid / (ld)small.p.size();
    if (pointInConvexRobust(large, centroid, bound_eps * 0.5) == 2) return true;
    for (size_t i = 0; i < small.p.size(); ++i) {
        Pt mid = (small.p[i] + small.p[(i + 1) % small.p.size()]) * 0.5;
        if (pointInConvexRobust(large, mid, bound_eps * 0.5) == 2) return true;
    }
    return false;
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

            ld areaTol = 1e-9 * std::max<ld>(1.0, std::max(big.area, cells[id].area));
            bool equivalent = cellEquivalent(cells[id], big);
            bool strictInside = cellHasStrictSampleInside(cells[id], big);
            if (equivalent || (big.area - cells[id].area > areaTol && strictInside)) {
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
    Pt ab;
    Box box;
    ld len2 = 0;
    ld cx = 0;
    ld cy = 0;
};

static inline bool segmentLess(const Segment& a, const Segment& b) {
    if (lexPt(a.a, b.a)) return true;
    if (lexPt(b.a, a.a)) return false;
    return lexPt(a.b, b.b);
}

static inline bool sameSegment(const Segment& a, const Segment& b) {
    return samePt(a.a, b.a) && samePt(a.b, b.b);
}

static inline void canonicalizeSegment(Segment& s) {
    if (lexPt(s.b, s.a)) std::swap(s.a, s.b);
    s.ab = s.b - s.a;
    s.len2 = norm2(s.ab);
    s.cx = s.a.x + s.b.x;
    s.cy = s.a.y + s.b.y;
    s.box = Box();
    s.box.add(s.a);
    s.box.add(s.b);
}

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
    vector<int> bucketCount;
    vector<int> offset;
    vector<int> items;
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
        bucketCount.assign(nx * ny, 0);
        offset.clear();
        items.clear();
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
                ++bucketCount[bid];
            }
        }
    }

    void finalize() {
        if (!ready) return;
        int total = nx * ny;
        offset.assign(total + 1, 0);
        for (int i = 0; i < total; ++i) offset[i + 1] = offset[i] + bucketCount[i];
        items.assign(val.size(), -1);
        vector<int> cursor = offset;
        for (int bid = 0; bid < total; ++bid) {
            for (int ptr = head[bid]; ptr != -1; ptr = next_node[ptr]) {
                items[cursor[bid]++] = val[ptr];
            }
        }
        head.clear();
        next_node.clear();
        val.clear();
        bucketCount.clear();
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
        ld axx = 0;
        ld axy = 0;
        ld right0 = 0;
        ld left0 = 0;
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
            axes.push_back({ax.x, ax.y, pa.second - pb.first, pb.second - pa.first});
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
            ld ofs = shift.x * ad.axx + shift.y * ad.axy;
            ld overlapRight = ad.right0 - ofs;
            ld overlapLeft = ad.left0 + ofs;

            if (overlapRight <= sep_eps || overlapLeft <= sep_eps) return {0, 0};

            if (overlapRight < overlapLeft) {
                if (overlapRight < bestOverlap) {
                    bestOverlap = overlapRight;
                    bestVector = {ad.axx * overlapRight, ad.axy * overlapRight};
                }
            } else {
                if (overlapLeft < bestOverlap) {
                    bestOverlap = overlapLeft;
                    bestVector = {-ad.axx * overlapLeft, -ad.axy * overlapLeft};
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
    vector<unsigned char> bucketState;
    vector<array<int, 16>> bucketSeedSegs;
    vector<unsigned char> bucketSeedCount;
    vector<int> bucketBoundaryOffset;
    vector<int> bucketBoundaryItems;
    bool useBoundaryBucketSeeds = false;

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

        if (cellGrid.ready) {
            int bid = cellGrid.id(cellGrid.clampX(q.x), cellGrid.clampY(q.y));
            for (int ptr = cellGrid.offset[bid]; ptr < cellGrid.offset[bid + 1]; ++ptr) {
                int id = cellGrid.items[ptr];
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

        if (cellGrid.ready) {
            int bid = cellGrid.id(cellGrid.clampX(q.x), cellGrid.clampY(q.y));
            for (int ptr = cellGrid.offset[bid]; ptr < cellGrid.offset[bid + 1]; ++ptr) {
                int id = cellGrid.items[ptr];
                if (id == skipCell) continue;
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

    static Pt nearestPointOnSegment(const Pt& p, const Segment& s) {
        if (s.len2 <= dedup_eps) return s.a;
        ld t = dot(p - s.a, s.ab) / s.len2;
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        return s.a + s.ab * t;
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

    static bool segmentIntersectsRect(const Pt& a, const Pt& b, ld minx, ld miny, ld maxx, ld maxy) {
        ld t0 = 0.0;
        ld t1 = 1.0;
        ld dx = b.x - a.x;
        ld dy = b.y - a.y;

        auto clip = [&](ld p, ld q) {
            if (fast_abs(p) <= dedup_eps) return q >= -bound_eps;
            ld r = q / p;
            if (p < 0) {
                if (r > t1 + dedup_eps) return false;
                if (r > t0) t0 = r;
            } else {
                if (r < t0 - dedup_eps) return false;
                if (r < t1) t1 = r;
            }
            return true;
        };

        return clip(-dx, a.x - minx) && clip(dx, maxx - a.x) &&
               clip(-dy, a.y - miny) && clip(dy, maxy - a.y) &&
               t0 <= t1 + dedup_eps;
    }

    void collectSplitEdgeParams(vector<EdgeInfo>& edges, vector<vector<ld>>& params) const {
        edges.clear();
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
        params.assign(E, {});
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
            pairKeys.reserve(std::max<size_t>(1024, totalRefs));

            for (const auto& bucket : edgeGrid.buckets) {
                int m = (int)bucket.size();
                for (int ii = 0; ii < m; ++ii) {
                    int i = bucket[ii];
                    for (int jj = ii + 1; jj < m; ++jj) {
                        int j = bucket[jj];
                        int a = std::min(i, j);
                        int b = std::max(i, j);
                        pairKeys.push_back((std::uint64_t)(std::uint32_t)a << 32 | (std::uint32_t)b);
                    }
                }
            }

            std::sort(pairKeys.begin(), pairKeys.end());
            pairKeys.erase(std::unique(pairKeys.begin(), pairKeys.end()), pairKeys.end());
            for (std::uint64_t key : pairKeys) {
                int i = (int)(key >> 32);
                int j = (int)(key & 0xffffffffu);
                processPair(i, j);
            }
            usedGrid = true;
        }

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
    }

    vector<Segment> buildBoundarySegmentsOwnerProbe() const {
        if (cells.empty()) return {};

        vector<EdgeInfo> edges;
        vector<vector<ld>> params;
        collectSplitEdgeParams(edges, params);
        int E = (int)edges.size();
        if (E == 0) return {};

        vector<Segment> out;
        out.reserve(E * 2);

        ld diag = std::hypot(unionBox.maxx - unionBox.minx, unionBox.maxy - unionBox.miny);
        ld delta = std::min<ld>(1e-5, std::max<ld>(1e-8, diag * 1e-9));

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

                Pt probe = mid + edges[i].outward * delta;
                int probeState = pointInUnionExcept(probe, edges[i].cellId, bound_eps);
                if (probeState != 0) continue;

                Segment seg;
                seg.a = s;
                seg.b = t;
                canonicalizeSegment(seg);
                out.push_back(seg);
            }
        }

        return out;
    }

    vector<Segment> buildBoundarySegmentsFilled() const {
        if (cells.empty()) return {};

        vector<EdgeInfo> edges;
        vector<vector<ld>> params;
        collectSplitEdgeParams(edges, params);
        int E = (int)edges.size();
        if (E == 0) return {};

        vector<Segment> atoms;
        atoms.reserve(E * 2);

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

                Segment seg;
                seg.a = edges[i].a + dir * l;
                seg.b = edges[i].a + dir * r;
                if (dist2(seg.a, seg.b) <= dedup_eps * dedup_eps) continue;
                canonicalizeSegment(seg);
                atoms.push_back(seg);
            }
        }

        if (atoms.empty()) return {};

        std::sort(atoms.begin(), atoms.end(), segmentLess);
        atoms.erase(std::unique(atoms.begin(), atoms.end(), sameSegment), atoms.end());

        vector<Segment> out;
        out.reserve(atoms.size());

        ld diag = std::hypot(unionBox.maxx - unionBox.minx, unionBox.maxy - unionBox.miny);
        ld delta = std::min<ld>(1e-5, std::max<ld>(1e-8, diag * 1e-9));

        auto sideState = [&](const Pt& mid, const Pt& normal, ld sign) {
            static constexpr array<ld, 6> scales = {1.0, 0.5, 2.0, 0.25, 4.0, 8.0};
            for (ld scale : scales) {
                Pt probe = mid + normal * (sign * delta * scale);
                int st = pointInUnion(probe, sep_eps);
                if (st != 1) return st;
            }
            return 1;
        };

        for (const auto& seg : atoms) {
            Pt d = seg.b - seg.a;
            ld len = std::sqrt(std::max<ld>(0, norm2(d)));
            if (len <= dedup_eps) continue;

            Pt mid = (seg.a + seg.b) * 0.5;
            int midState = pointInUnion(mid, bound_eps);
            if (midState == 0) continue;

            Pt n = {-d.y / len, d.x / len};
            int leftState = sideState(mid, n, 1.0);
            int rightState = sideState(mid, n, -1.0);
            if ((leftState == 2 && rightState == 0) || (leftState == 0 && rightState == 2)) {
                out.push_back(seg);
            }
        }

        return out;
    }

    vector<Segment> buildBoundarySegments() const {
        vector<Segment> filled = buildBoundarySegmentsFilled();
        if (!filled.empty() || cells.empty()) return filled;
        return buildBoundarySegmentsOwnerProbe();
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
            ld ci = splitX ? boundary[i].cx : boundary[i].cy;
            ld cj = splitX ? boundary[j].cx : boundary[j].cy;
            if (fast_abs(ci - cj) > dedup_eps) return ci < cj;
            ld di = splitX ? boundary[i].cy : boundary[i].cx;
            ld dj = splitX ? boundary[j].cy : boundary[j].cx;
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

    void buildBucketStates() {
        if (!cellGrid.ready) {
            bucketState.clear();
            bucketBoundaryOffset.clear();
            bucketBoundaryItems.clear();
            useBoundaryBucketSeeds = false;
            return;
        }

        const int totalBuckets = cellGrid.nx * cellGrid.ny;
        bucketState.assign(totalBuckets, 0);
        bool preciseMarking = totalBuckets >= 128 && boundary.size() >= 32;
        vector<vector<int>> boundaryBuckets;
        if (preciseMarking) boundaryBuckets.assign(totalBuckets, {});
        useBoundaryBucketSeeds = preciseMarking;

        for (int segId = 0; segId < (int)boundary.size(); ++segId) {
            const auto& seg = boundary[segId];
            int x0 = cellGrid.clampX(seg.box.minx);
            int x1 = cellGrid.clampX(seg.box.maxx);
            int y0 = cellGrid.clampY(seg.box.miny);
            int y1 = cellGrid.clampY(seg.box.maxy);
            for (int y = y0; y <= y1; ++y) {
                ld by0 = cellGrid.miny + y * cellGrid.dy;
                ld by1 = by0 + cellGrid.dy;
                for (int x = x0; x <= x1; ++x) {
                    int bid = cellGrid.id(x, y);
                    if (!preciseMarking) {
                        bucketState[bid] = 1;
                        continue;
                    }
                    ld bx0 = cellGrid.minx + x * cellGrid.dx;
                    ld bx1 = bx0 + cellGrid.dx;
                    if (segmentIntersectsRect(seg.a, seg.b, bx0, by0, bx1, by1)) {
                        bucketState[bid] = 1;
                        boundaryBuckets[bid].push_back(segId);
                    }
                }
            }
        }

        if (preciseMarking) {
            bucketBoundaryOffset.assign(totalBuckets + 1, 0);
            for (int i = 0; i < totalBuckets; ++i) {
                auto& ids = boundaryBuckets[i];
                std::sort(ids.begin(), ids.end());
                ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
                bucketBoundaryOffset[i + 1] = bucketBoundaryOffset[i] + (int)ids.size();
            }
            bucketBoundaryItems.assign(bucketBoundaryOffset.back(), -1);
            for (int i = 0; i < totalBuckets; ++i) {
                int ptr = bucketBoundaryOffset[i];
                for (int segId : boundaryBuckets[i]) bucketBoundaryItems[ptr++] = segId;
            }
        } else {
            bucketBoundaryOffset.clear();
            bucketBoundaryItems.clear();
        }

        for (int y = 0; y < cellGrid.ny; ++y) {
            for (int x = 0; x < cellGrid.nx; ++x) {
                int id = cellGrid.id(x, y);
                if (bucketState[id] == 1) continue;
                Pt center{cellGrid.minx + (x + 0.5) * cellGrid.dx, cellGrid.miny + (y + 0.5) * cellGrid.dy};
                int st = pointInUnion(center, bound_eps);
                bucketState[id] = (st == 2 ? (unsigned char)2 : (st == 0 ? (unsigned char)0 : (unsigned char)1));
            }
        }
    }

    void nearestBoundarySeedDfs(int u, const Pt& q, ld& best, int& bestSeg) const {
        const BVHNode& nd = segTree[u];
        if (rectMinDist2(q, nd.box) > best + 1e-18) return;

        if (nd.cnt > 0) {
            for (int i = 0; i < nd.cnt; ++i) {
                int segId = segOrd[nd.start + i];
                Pt cand = nearestPointOnSegment(q, boundary[segId]);
                ld d2 = dist2(q, cand);
                if (d2 < best) {
                    best = d2;
                    bestSeg = segId;
                }
            }
            return;
        }

        ld dl = rectMinDist2(q, segTree[nd.l].box);
        ld dr = rectMinDist2(q, segTree[nd.r].box);

        if (dl < dr) {
            nearestBoundarySeedDfs(nd.l, q, best, bestSeg);
            if (dr <= best + 1e-18) nearestBoundarySeedDfs(nd.r, q, best, bestSeg);
        } else {
            nearestBoundarySeedDfs(nd.r, q, best, bestSeg);
            if (dl <= best + 1e-18) nearestBoundarySeedDfs(nd.l, q, best, bestSeg);
        }
    }

    void buildBucketSeeds() {
        if (!cellGrid.ready || boundary.empty() || segRoot == -1) {
            bucketSeedSegs.clear();
            bucketSeedCount.clear();
            return;
        }

        int totalBuckets = cellGrid.nx * cellGrid.ny;
        bucketSeedSegs.assign(totalBuckets, {});
        bucketSeedCount.assign(totalBuckets, 0);
        static constexpr array<ld, 9> sx = {0.0, 0.5, 1.0, 0.0, 0.5, 1.0, 0.0, 0.5, 1.0};
        static constexpr array<ld, 9> sy = {0.0, 0.0, 0.0, 0.5, 0.5, 0.5, 1.0, 1.0, 1.0};
        vector<int> seen(boundary.size(), -1);

        for (int y = 0; y < cellGrid.ny; ++y) {
            for (int x = 0; x < cellGrid.nx; ++x) {
                int bid = cellGrid.id(x, y);
                if (!bucketState.empty() && bucketState[bid] == 0) continue;

                ld x0 = cellGrid.minx + x * cellGrid.dx;
                ld y0 = cellGrid.miny + y * cellGrid.dy;
                array<int, 16> seeds;
                seeds.fill(-1);
                int count = 0;

                if (useBoundaryBucketSeeds && !bucketBoundaryOffset.empty()) {
                    Pt center{x0 + 0.5 * cellGrid.dx, y0 + 0.5 * cellGrid.dy};
                    vector<std::pair<ld, int>> cand;
                    for (int yy = std::max(0, y - 1); yy <= std::min(cellGrid.ny - 1, y + 1); ++yy) {
                        for (int xx = std::max(0, x - 1); xx <= std::min(cellGrid.nx - 1, x + 1); ++xx) {
                            int nb = cellGrid.id(xx, yy);
                            for (int ptr = bucketBoundaryOffset[nb]; ptr < bucketBoundaryOffset[nb + 1]; ++ptr) {
                                int segId = bucketBoundaryItems[ptr];
                                if (seen[segId] == bid) continue;
                                seen[segId] = bid;
                                Pt candPt = nearestPointOnSegment(center, boundary[segId]);
                                cand.push_back({dist2(center, candPt), segId});
                            }
                        }
                    }
                    if (!cand.empty()) {
                        int take = std::min<int>(16, cand.size());
                        std::nth_element(cand.begin(), cand.begin() + (take - 1), cand.end(),
                                         [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; });
                        std::sort(cand.begin(), cand.begin() + take,
                                  [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; });
                        for (int i = 0; i < take; ++i) seeds[count++] = cand[i].second;
                    }
                }

                if (count > 0) {
                    bucketSeedSegs[bid] = seeds;
                    bucketSeedCount[bid] = (unsigned char)count;
                    continue;
                }

                for (int k = 0; k < 9; ++k) {
                    ld best = std::numeric_limits<ld>::infinity();
                    int bestSeg = -1;
                    Pt probe{x0 + sx[k] * cellGrid.dx, y0 + sy[k] * cellGrid.dy};
                    nearestBoundarySeedDfs(segRoot, probe, best, bestSeg);
                    if (bestSeg < 0 && !boundary.empty()) bestSeg = 0;
                    bool seen = false;
                    for (int t = 0; t < count; ++t) {
                        if (seeds[t] == bestSeg) {
                            seen = true;
                            break;
                        }
                    }
                    if (!seen && bestSeg >= 0) seeds[count++] = bestSeg;
                }
                bucketSeedSegs[bid] = seeds;
                bucketSeedCount[bid] = (unsigned char)count;
            }
        }
    }

    int queryUnionState(const Pt& q) const {
        if (cells.empty()) return 0;
        if (!unionBox.contains(q, bound_eps)) return 0;
        if (cellGrid.ready && !bucketState.empty()) {
            int id = cellGrid.id(cellGrid.clampX(q.x), cellGrid.clampY(q.y));
            unsigned char st = bucketState[id];
            if (st == 0 || st == 2) return st;
        }
        return pointInUnion(q, bound_eps);
    }

    static Pt extendAlongDirection(const Pt& v, ld push) {
        ld len2 = norm2(v);
        if (len2 <= dedup_eps * dedup_eps) return v;
        ld len = std::sqrt(len2);
        ld scale = 1.0 + push / len;
        return v * scale;
    }

    bool certifyDirectionalAnswer(const Pt& q, const Pt& base, Pt& certified) const {
        static constexpr array<ld, 9> pushes = {0.0, 2e-6, 5e-6, 1e-5, 2e-5, 5e-5, 1e-4, 2e-4, 5e-4};
        ld len2 = norm2(base);
        if (len2 <= dedup_eps * dedup_eps) return false;
        for (ld push : pushes) {
            Pt trial = extendAlongDirection(base, push);
            if (pointInUnion(q + trial, bound_eps) == 0) {
                certified = trial;
                return true;
            }
        }
        return false;
    }

    bool certifySegmentNormalAnswer(const Pt& q, int segId, const Pt& boundaryPt, Pt& certified) const {
        const Segment& seg = boundary[segId];
        if (seg.len2 <= dedup_eps * dedup_eps) return false;

        ld len = std::sqrt(seg.len2);
        Pt n = {-seg.ab.y / len, seg.ab.x / len};
        Pt mid = (seg.a + seg.b) * 0.5;

        ld diag = std::hypot(unionBox.maxx - unionBox.minx, unionBox.maxy - unionBox.miny);
        ld probe = std::min<ld>(1e-5, std::max<ld>(1e-8, diag * 1e-9));

        int leftState = pointInUnion(mid + n * probe, bound_eps);
        int rightState = pointInUnion(mid - n * probe, bound_eps);

        Pt outward;
        bool ok = false;
        if (leftState == 0 && rightState != 0) {
            outward = n;
            ok = true;
        } else if (rightState == 0 && leftState != 0) {
            outward = n * -1.0;
            ok = true;
        }
        if (!ok) return false;

        static constexpr array<ld, 7> pushes = {1e-6, 2e-6, 5e-6, 1e-5, 2e-5, 5e-5, 1e-4};
        for (ld push : pushes) {
            Pt trialPoint = boundaryPt + outward * push;
            if (pointInUnion(trialPoint, bound_eps) == 0) {
                certified = trialPoint - q;
                return true;
            }
        }
        return false;
    }

    void collectNearestSegmentCandidates(const Pt& q, int maxCand, vector<int>& outIds) const {
        outIds.clear();
        if (boundary.empty() || maxCand <= 0) return;

        vector<std::pair<ld, int>> best;
        best.reserve((size_t)maxCand);

        auto consider = [&](int segId) {
            if (segId < 0) return;
            for (const auto& item : best) {
                if (item.second == segId) return;
            }
            Pt cand = nearestPointOnSegment(q, boundary[segId]);
            ld d2 = dist2(q, cand);
            if ((int)best.size() < maxCand) {
                best.push_back({d2, segId});
                return;
            }
            int worst = 0;
            for (int i = 1; i < maxCand; ++i) {
                if (best[i].first > best[worst].first) worst = i;
            }
            if (d2 < best[worst].first) best[worst] = {d2, segId};
        };

        if (cellGrid.ready && !bucketSeedCount.empty()) {
            int bid = cellGrid.id(cellGrid.clampX(q.x), cellGrid.clampY(q.y));
            for (int i = 0; i < bucketSeedCount[bid]; ++i) consider(bucketSeedSegs[bid][i]);
        }

        if (segRoot == -1) {
            for (int segId = 0; segId < (int)boundary.size(); ++segId) consider(segId);
        } else {
            struct NodeJob {
                ld lower;
                int node;
                bool operator<(const NodeJob& o) const { return lower > o.lower; }
            };

            std::priority_queue<NodeJob> pq;
            pq.push({rectMinDist2(q, segTree[segRoot].box), segRoot});

            auto worstBest = [&]() {
                if ((int)best.size() < maxCand) return std::numeric_limits<ld>::infinity();
                ld worst = best[0].first;
                for (const auto& item : best) {
                    if (item.first > worst) worst = item.first;
                }
                return worst;
            };

            while (!pq.empty()) {
                NodeJob job = pq.top();
                pq.pop();
                if (job.lower > worstBest() + 1e-18) break;

                const BVHNode& nd = segTree[job.node];
                if (nd.cnt > 0) {
                    for (int i = 0; i < nd.cnt; ++i) consider(segOrd[nd.start + i]);
                    continue;
                }

                pq.push({rectMinDist2(q, segTree[nd.l].box), nd.l});
                pq.push({rectMinDist2(q, segTree[nd.r].box), nd.r});
            }
        }

        std::sort(best.begin(), best.end(), [&](const auto& lhs, const auto& rhs) {
            if (lhs.first != rhs.first) return lhs.first < rhs.first;
            return lhs.second < rhs.second;
        });
        outIds.reserve(best.size());
        for (const auto& item : best) outIds.push_back(item.second);
    }

    Pt certifiedBoundaryVector(const Pt& q) const {
        Pt primary = nearestBoundaryVector(q);
        Pt certified{0, 0};
        if (certifyDirectionalAnswer(q, primary, certified)) return certified;

        vector<int> candidates;
        collectNearestSegmentCandidates(q, 12, candidates);
        for (int segId : candidates) {
            Pt boundaryPt = nearestPointOnSegment(q, boundary[segId]);
            Pt base = boundaryPt - q;
            if (certifyDirectionalAnswer(q, base, certified)) return certified;
            if (certifySegmentNormalAnswer(q, segId, boundaryPt, certified)) return certified;
        }

        if (certifyDirectionalAnswer(q, extendAlongDirection(primary, 1e-3), certified)) return certified;
        return primary;
    }

    void nearestBoundaryDfs(int u, const Pt& q, ld& best, Pt& bestp) const {
        const BVHNode& nd = segTree[u];
        if (rectMinDist2(q, nd.box) > best + 1e-18) return;

        if (nd.cnt > 0) {
            for (int i = 0; i < nd.cnt; ++i) {
                const Segment& s = boundary[segOrd[nd.start + i]];
                Pt cand = nearestPointOnSegment(q, s);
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

        if (cellGrid.ready && !bucketSeedCount.empty()) {
            int bid = cellGrid.id(cellGrid.clampX(q.x), cellGrid.clampY(q.y));
            for (int i = 0; i < bucketSeedCount[bid]; ++i) {
                int seedId = bucketSeedSegs[bid][i];
                if (seedId < 0) continue;
                Pt cand = nearestPointOnSegment(q, boundary[seedId]);
                ld d2 = dist2(q, cand);
                if (d2 < best) {
                    best = d2;
                    bestp = cand;
                }
            }
        }

        if (segRoot != -1) {
            nearestBoundaryDfs(segRoot, q, best, bestp);
        } else {
            for (const auto& seg : boundary) {
                Pt cand = nearestPointOnSegment(q, seg);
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
        auto partsA = buildConvexParts(A);
        auto partsB = buildConvexParts(B);

        vector<PolyCell> raw;
        raw.reserve(partsA.size() * partsB.size());
        for (const auto& pa : partsA) {
            for (const auto& pb : partsB) {
                PolyCell cell = convexPairMinkowskiCell(pa, pb);
                if (cell.p.size() >= 3 && cell.area > sep_eps) raw.push_back(std::move(cell));
            }
        }

        raw = dedupExactCells(std::move(raw));
        cells = pruneContainedCells(std::move(raw));

        unionBox = Box();
        for (const auto& c : cells) {
            unionBox.add({c.box.minx, c.box.miny});
            unionBox.add({c.box.maxx, c.box.maxy});
        }
        if (cells.empty()) {
            unionBox.minx = unionBox.miny = unionBox.maxx = unionBox.maxy = 0;
            bucketSeedSegs.clear();
            bucketSeedCount.clear();
        }

        int cellTargetBins = std::max(4, (int)std::sqrt((ld)cells.size()) * 2 + 1);
        cellGrid.init(unionBox, cellTargetBins * cellTargetBins);
        for (int i = 0; i < (int)cells.size(); ++i) cellGrid.addBox(cells[i].box, i);
        cellGrid.finalize();

        boundary = buildBoundarySegments();
        buildBucketStates();
        buildSegBVHIndex();
        buildBucketSeeds();
    }

    Pt solve(const Pt& q) const {
        if (queryUnionState(q) != 2) return {0, 0};
        Pt ans = certifiedBoundaryVector(q);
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
        // Stage 1: cleanup and orientation.
        A = cleanPolygon(A);
        B = cleanPolygon(B);

        if (polygonArea2(A) < 0) std::reverse(A.begin(), A.end());
        if (polygonArea2(B) < 0) std::reverse(B.begin(), B.end());

        // Stage 2: choose query pipeline.
        convexMode = isConvexCCW(A) && isConvexCCW(B);

        // Stage 3: preprocess query structures.
        if (convexMode) convex.build(A, B);
        else general.build(A, B);
    }

    Pt solve(const Pt& q) const {
        return convexMode ? convex.solve(q) : general.solve(q);
    }

    vector<Pt> solveBatch(const vector<Pt>& queries) const {
        vector<Pt> answers(queries.size());
        for (size_t i = 0; i < queries.size(); ++i) answers[i] = solve(queries[i]);
        return answers;
    }
};

int main() {
    std::ios::sync_with_stdio(false);
    cout.tie(nullptr);
    FastCharInput in;

    int n1 = 0;
    int n2 = 0;
    if (!in.readInt(n1) || !in.readInt(n2)) return 0;

    vector<Pt> A(n1), B(n2);
    for (int i = 0; i < n1; ++i) {
        if (!in.readDouble(A[i].x) || !in.readDouble(A[i].y)) return 0;
    }
    for (int i = 0; i < n2; ++i) {
        if (!in.readDouble(B[i].x) || !in.readDouble(B[i].y)) return 0;
    }

    string tok;
    if (!in.readToken(tok)) return 0;

    bool interactive = false;
    int m = 0;
    Solver solver;

    if (tok == "OK") {
        interactive = true;
        solver.build(A, B);
        cout << "OK\n";
        cout.flush();
        if (!in.readInt(m)) return 0;
    } else {
        try {
            m = std::stoi(tok);
        } catch (...) {
            return 0;
        }
        solver.build(A, B);
    }

    string out;
    out.reserve((size_t)m * 32 + 32);
    out += std::to_string(m);
    out.push_back('\n');
    for (int i = 0; i < m; ++i) {
        Pt q;
        if (!in.readDouble(q.x) || !in.readDouble(q.y)) return 0;
        Pt ans = stabilizeAnswer(solver.solve(q));
        appendFixed5(out, ans.x);
        out.push_back(' ');
        appendFixed5(out, ans.y);
        out.push_back('\n');
    }

    if (interactive) {
        string ok2;
        if (!in.readToken(ok2) || ok2 != "OK") return 0;
    }
    out += "OK\n";

    cout.write(out.data(), (std::streamsize)out.size());
    if (interactive) cout.flush();
    return 0;
}
