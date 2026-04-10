#pragma GCC optimize("O3,unroll-loops")

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <numeric>
#include <string>
#include <unordered_map>
#include <vector>

using std::array;
using std::cin;
using std::cout;
using std::size_t;
using std::string;
using std::vector;

using ld = double;

static constexpr ld dedup_eps = 1e-12;
static constexpr ld sep_eps = 1e-10;
static constexpr ld bound_eps = 5e-10;

static inline ld fast_abs(ld x) { return x < 0 ? -x : x; }

// 原生 5 位小数输出，绝对防止字符串匹配失败
static inline void appendFixed5(string& out, ld v) {
    long long scaled = (long long)std::llround(v * 100000.0);
    if (scaled < 0) {
        out.push_back('-');
        scaled = -scaled;
    }
    long long ip = scaled / 100000;
    int fp = (int)(scaled % 100000);

    char digits[32];
    int pos = 0;
    do {
        digits[pos++] = char('0' + (ip % 10));
        ip /= 10;
    } while (ip > 0);
    while (pos > 0) out.push_back(digits[--pos]);

    out.push_back('.');
    int div = 10000;
    while (div > 0) {
        out.push_back(char('0' + (fp / div)));
        fp %= div;
        div /= 10;
    }
}

struct Pt {
    ld x = 0, y = 0;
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
    ld minx, maxx, miny, maxy;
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
    Box b; for (const auto& v : p) b.add(v); return b;
}

static inline Box mergeBox(const Box& a, const Box& b) {
    Box c;
    c.minx = std::min(a.minx, b.minx); c.maxx = std::max(a.maxx, b.maxx);
    c.miny = std::min(a.miny, b.miny); c.maxy = std::max(a.maxy, b.maxy);
    return c;
}

static inline Box shiftBox(const Box& b, const Pt& s) {
    Box c;
    c.minx = b.minx + s.x; c.maxx = b.maxx + s.x;
    c.miny = b.miny + s.y; c.maxy = b.maxy + s.y;
    return c;
}

static inline bool boxOverlapShifted(const Box& a, const Box& b, const Pt& s, ld e = 0) {
    if (a.maxx < b.minx + s.x - e || b.maxx + s.x < a.minx - e) return false;
    if (a.maxy < b.miny + s.y - e || b.maxy + s.y < a.miny - e) return false;
    return true;
}

static ld polygonArea2(const vector<Pt>& p) {
    ld s = 0; int n = (int)p.size();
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

static bool pointInTriangleInclusive(const Pt& p, const Pt& a, const Pt& b, const Pt& c) {
    ld c1 = cross(a, b, p), c2 = cross(b, c, p), c3 = cross(c, a, p);
    bool nonneg = (c1 >= -bound_eps && c2 >= -bound_eps && c3 >= -bound_eps);
    bool nonpos = (c1 <= bound_eps && c2 <= bound_eps && c3 <= bound_eps);
    return nonneg || nonpos;
}

static bool pointOnSegmentInclusive(const Pt& p, const Pt& a, const Pt& b, ld eps = bound_eps) {
    if (fast_abs(cross(a, b, p)) > eps) return false;
    return dot(p - a, p - b) <= eps;
}

static Pt inflateVector(Pt v, ld margin) {
    if (margin <= 0) return v;
    ld len2 = norm2(v);
    if (len2 <= dedup_eps) return v;
    ld len = std::sqrt(len2);
    return v * ((len + margin) / len);
}

static vector<Pt> normalizeConvexPolygon(vector<Pt> poly) {
    poly = cleanPolygon(poly);
    if (poly.size() < 3) return poly;
    if (polygonArea2(poly) < 0) std::reverse(poly.begin(), poly.end());

    bool changed = true;
    while (changed && poly.size() >= 3) {
        changed = false;
        vector<Pt> out;
        out.reserve(poly.size());
        int n = (int)poly.size();
        for (int i = 0; i < n; ++i) {
            const Pt& prv = poly[(i - 1 + n) % n];
            const Pt& cur = poly[i];
            const Pt& nxt = poly[(i + 1) % n];
            if (samePt(cur, prv)) {
                changed = true;
                continue;
            }
            if (fast_abs(cross(prv, cur, nxt)) <= dedup_eps) {
                changed = true;
                continue;
            }
            out.push_back(cur);
        }
        poly.swap(out);
    }

    rotateToCanonicalStart(poly);
    return poly;
}

static vector<Pt> convexHull(vector<Pt> pts) {
    pts = cleanPolygon(pts);
    std::sort(pts.begin(), pts.end(), [](const Pt& a, const Pt& b) { return lexPt(a, b); });
    pts.erase(std::unique(pts.begin(), pts.end(), [](const Pt& a, const Pt& b) { return samePt(a, b); }), pts.end());
    if (pts.size() <= 2) return pts;

    vector<Pt> lower, upper;
    lower.reserve(pts.size());
    upper.reserve(pts.size());

    for (const auto& p : pts) {
        while (lower.size() >= 2 &&
               cross(lower[lower.size() - 2], lower.back(), p) <= dedup_eps) {
            lower.pop_back();
        }
        lower.push_back(p);
    }
    for (int i = (int)pts.size() - 1; i >= 0; --i) {
        const Pt& p = pts[i];
        while (upper.size() >= 2 &&
               cross(upper[upper.size() - 2], upper.back(), p) <= dedup_eps) {
            upper.pop_back();
        }
        upper.push_back(p);
    }

    lower.pop_back();
    upper.pop_back();
    lower.insert(lower.end(), upper.begin(), upper.end());
    return normalizeConvexPolygon(std::move(lower));
}

static vector<Pt> convexMinkowskiSum(vector<Pt> A, vector<Pt> B) {
    A = normalizeConvexPolygon(std::move(A));
    B = normalizeConvexPolygon(std::move(B));
    if (A.empty() || B.empty()) return {};

    rotateToCanonicalStart(A);
    rotateToCanonicalStart(B);
    int n = (int)A.size(), m = (int)B.size();

    A.push_back(A[0]);
    A.push_back(A[1 % n]);
    B.push_back(B[0]);
    B.push_back(B[1 % m]);

    vector<Pt> out;
    out.reserve((size_t)n + (size_t)m);
    out.push_back(A[0] + B[0]);

    int i = 0, j = 0;
    while (i < n || j < m) {
        Pt ea = A[i + 1] - A[i];
        Pt eb = B[j + 1] - B[j];
        ld cr = cross(ea, eb);
        if (j == m || (i < n && cr > dedup_eps)) {
            ++i;
        } else if (i == n || cr < -dedup_eps) {
            ++j;
        } else {
            ++i;
            ++j;
        }
        out.push_back(A[i] + B[j]);
    }
    if (!out.empty()) out.pop_back();
    return normalizeConvexPolygon(std::move(out));
}

static int pointInConvexPolygonLog(const vector<Pt>& poly, const Pt& q, ld eps = bound_eps) {
    int n = (int)poly.size();
    if (n < 3) return 0;

    ld c1 = cross(poly[0], poly[1], q);
    if (c1 < -eps) return 0;
    if (fast_abs(c1) <= eps) return pointOnSegmentInclusive(q, poly[0], poly[1], eps) ? 1 : 0;

    ld c2 = cross(poly[0], poly[n - 1], q);
    if (c2 > eps) return 0;
    if (fast_abs(c2) <= eps) return pointOnSegmentInclusive(q, poly[0], poly[n - 1], eps) ? 1 : 0;

    int l = 1, r = n - 1;
    while (r - l > 1) {
        int mid = (l + r) >> 1;
        if (cross(poly[0], poly[mid], q) >= 0) l = mid;
        else r = mid;
    }

    ld c = cross(poly[l], poly[(l + 1) % n], q);
    if (c < -eps) return 0;
    if (fast_abs(c) <= eps && pointOnSegmentInclusive(q, poly[l], poly[(l + 1) % n], eps)) return 1;
    return 2;
}

// 极其稳定的 Ear Clipping 三角剖分
static vector<array<Pt, 3>> triangulateEarClipping(vector<Pt> poly) {
    vector<array<Pt, 3>> tris;
    int n = (int)poly.size();
    if (n < 3) return tris;
    if (polygonArea2(poly) < 0) std::reverse(poly.begin(), poly.end());
    if (n == 3) { tris.push_back({poly[0], poly[1], poly[2]}); return tris; }

    bool allConvex = true;
    for (int i = 0; i < n; ++i) {
        if (cross(poly[(i - 1 + n) % n], poly[i], poly[(i + 1) % n]) <= sep_eps) {
            allConvex = false; break;
        }
    }
    if (allConvex) {
        tris.reserve(n - 2);
        for (int i = 1; i + 1 < n; ++i) tris.push_back({poly[0], poly[i], poly[i + 1]});
        return tris;
    }

    vector<int> prv(n), nxt(n);
    vector<char> alive(n, 1), reflex(n, 0);
    for (int i = 0; i < n; ++i) { prv[i] = (i - 1 + n) % n; nxt[i] = (i + 1) % n; }

    auto refreshReflex = [&](int i) {
        if (!alive[i]) return;
        reflex[i] = cross(poly[prv[i]], poly[i], poly[nxt[i]]) <= sep_eps;
    };
    for (int i = 0; i < n; ++i) refreshReflex(i);

    auto isEar = [&](int i) {
        if (!alive[i] || reflex[i]) return false;
        int ip = prv[i], in = nxt[i];
        const Pt& a = poly[ip], &b = poly[i], &c = poly[in];
        Box triBox; triBox.add(a); triBox.add(b); triBox.add(c);
        for (int j = nxt[in]; j != ip; j = nxt[j]) {
            if (reflex[j] && triBox.contains(poly[j], bound_eps) && pointInTriangleInclusive(poly[j], a, b, c)) return false;
        }
        return true;
    };

    int aliveCount = n, guard = 0, cursor = 0;
    tris.reserve(n - 2);

    while (aliveCount > 3 && guard < n * n * 6) {
        bool cut = false;
        int start = cursor;
        for (int step = 0; step < n; ++step) {
            int i = (start + step) % n;
            if (!alive[i] || !isEar(i)) continue;
            int ip = prv[i], in = nxt[i];
            tris.push_back({poly[ip], poly[i], poly[in]});
            alive[i] = 0; nxt[ip] = in; prv[in] = ip;
            --aliveCount;
            refreshReflex(ip); refreshReflex(in);
            cursor = in; cut = true; break;
        }
        if (!cut) break;
        ++guard;
    }

    vector<int> rest; rest.reserve(3);
    for (int i = 0; i < n; ++i) if (alive[i]) rest.push_back(i);
    if (rest.size() == 3) {
        tris.push_back({poly[rest[0]], poly[rest[1]], poly[rest[2]]});
    } else {
        vector<Pt> fallback; fallback.reserve(rest.size());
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

struct HalfPlane { Pt n; ld rhs; };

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
        Pt a = c.p[i], b = c.p[(i + 1) % n], e = b - a;
        ld len = std::sqrt(std::max<ld>(0, norm2(e)));
        Pt out = (len <= dedup_eps ? Pt{0, 0} : Pt{e.y / len, -e.x / len});
        c.hp[i] = {out, dot(out, a)};
    }
}

// 核心优化 1：零内存分配。纯栈上 $3 \times 3 = 9$ 点极角排序生成闵氏差凸壳
static PolyCell triMinkowskiCell(const array<Pt, 3>& ta, const array<Pt, 3>& tb) {
    Pt pts[9];
    int idx = 0;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) pts[idx++] = ta[i] - tb[j];
    }
    
    std::sort(pts, pts + 9, [](const Pt& a, const Pt& b) { return lexPt(a, b); });
    
    Pt hull[18];
    int k = 0;
    for (int i = 0; i < 9; ++i) {
        while (k >= 2 && cross(hull[k - 2], hull[k - 1], pts[i]) <= sep_eps) k--;
        hull[k++] = pts[i];
    }
    for (int i = 7, t = k + 1; i >= 0; --i) {
        while (k >= t && cross(hull[k - 2], hull[k - 1], pts[i]) <= sep_eps) k--;
        hull[k++] = pts[i];
    }
    if (k > 0) k--;

    PolyCell res;
    if (k >= 3) {
        res.p.assign(hull, hull + k);
        ld a2 = polygonArea2(res.p);
        if (fast_abs(a2) > sep_eps) {
            if (a2 < 0) std::reverse(res.p.begin(), res.p.end());
            rotateToCanonicalStart(res.p);
            res.box = boxOf(res.p);
            res.area = fast_abs(a2) * 0.5;
            buildHalfPlanes(res);
        } else {
            res.p.clear();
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
    if (q.x < poly.box.minx - eps || q.x > poly.box.maxx + eps || q.y < poly.box.miny - eps || q.y > poly.box.maxy + eps) return 0;
    bool on = false;
    for (const auto& h : poly.hp) {
        ld d = h.n.x * q.x + h.n.y * q.y - h.rhs; 
        if (d > eps) return 0;
        if (d >= -eps) on = true; 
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

struct CellSignature {
    int n = 0;
    long long area = 0, minx = 0, maxx = 0, miny = 0, maxy = 0;
    std::uint64_t edgeHash = 0;
    bool operator==(const CellSignature& o) const {
        return n == o.n && area == o.area && minx == o.minx && maxx == o.maxx && miny == o.miny && maxy == o.maxy && edgeHash == o.edgeHash;
    }
};

struct CellSignatureHash {
    std::size_t operator()(const CellSignature& s) const noexcept {
        std::size_t h = (std::size_t)s.edgeHash;
        auto mix = [&](std::uint64_t v) { h ^= (std::size_t)v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); };
        mix(s.n); mix(s.area); mix(s.minx); mix(s.maxx); mix(s.miny); mix(s.maxy);
        return h;
    }
};

static inline long long quantizeSignature(ld x) { return std::llround(x / 1e-9); }

static CellSignature buildCellSignature(const PolyCell& cell) {
    CellSignature sig;
    sig.n = (int)cell.p.size();
    sig.area = quantizeSignature(cell.area);
    sig.minx = quantizeSignature(cell.box.minx); sig.maxx = quantizeSignature(cell.box.maxx);
    sig.miny = quantizeSignature(cell.box.miny); sig.maxy = quantizeSignature(cell.box.maxy);

    std::uint64_t edgeHash = 1469598103934665603ull;
    for (size_t i = 0; i < cell.p.size(); ++i) {
        Pt e = cell.p[(i + 1) % cell.p.size()] - cell.p[i];
        std::uint64_t dx = (std::uint64_t)quantizeSignature(e.x);
        std::uint64_t dy = (std::uint64_t)quantizeSignature(e.y);
        edgeHash ^= dx + 0x9e3779b97f4a7c15ull + (edgeHash << 6) + (edgeHash >> 2);
        edgeHash ^= dy + 0x9e3779b97f4a7c15ull + (edgeHash << 6) + (edgeHash >> 2);
    }
    sig.edgeHash = edgeHash; return sig;
}

static vector<PolyCell> dedupExactCells(vector<PolyCell> cells) {
    vector<PolyCell> uniq;
    uniq.reserve(cells.size());
    vector<int> head((cells.size() * 2) + 1, -1), next(cells.size(), -1);
    vector<CellSignature> sigs(cells.size());

    for (size_t i = 0; i < cells.size(); ++i) {
        sigs[i] = buildCellSignature(cells[i]);
        int bucket = CellSignatureHash()(sigs[i]) % head.size();
        bool dup = false;
        for (int p = head[bucket]; p != -1; p = next[p]) {
            if (sigs[i] == sigs[p] && cellEquivalent(cells[p], cells[i])) { dup = true; break; }
        }
        if (!dup) {
            next[i] = head[bucket]; head[bucket] = i;
            uniq.push_back(std::move(cells[i]));
        }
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

    vector<PolyCell> keep; keep.reserve(cells.size());
    for (int id : ord) {
        bool contained = false;
        for (const auto& big : keep) {
            if (big.area + sep_eps < cells[id].area) continue;
            if (!boxContains(big.box, cells[id].box, bound_eps)) continue;
            if (!cellContainedIn(cells[id], big)) continue;

            ld areaTol = 1e-9 * std::max<ld>(1.0, std::max(big.area, cells[id].area));
            if (big.area - cells[id].area > areaTol || cellEquivalent(cells[id], big) ||
                cellHasStrictVertexInside(cells[id], big)) {
                contained = true; break;
            }
        }
        if (!contained) keep.push_back(std::move(cells[id]));
    }
    return keep;
}

struct Segment {
    Pt a, b, ab;
    Box box;
    ld len2 = 0, cx = 0, cy = 0;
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
    s.box = Box(); s.box.add(s.a); s.box.add(s.b);
}

struct EdgeInfo { Pt a, b, outward; int cellId = -1; Box box; };

static inline void addUniqueParam(vector<ld>& ts, ld t) {
    if (t < -dedup_eps || t > 1 + dedup_eps) return;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    ts.push_back(t);
}

static void segmentIntersectionParams(const Pt& p, const Pt& p2, vector<ld>& tp,
                                      const Pt& q, const Pt& q2, vector<ld>& tq) {
    Pt r = p2 - p, s = q2 - q;
    ld rxs = cross(r, s), qpxr = cross(q - p, r);

    if (fast_abs(rxs) <= dedup_eps && fast_abs(qpxr) <= bound_eps) {
        ld rr = norm2(r), ss = norm2(s);
        if (rr <= dedup_eps || ss <= dedup_eps) return;

        ld t0 = dot(q - p, r) / rr, t1 = dot(q2 - p, r) / rr;
        if (t0 > t1) std::swap(t0, t1);
        ld lt = std::max<ld>(0, t0), rt = std::min<ld>(1, t1);
        if (lt <= rt + dedup_eps) { addUniqueParam(tp, lt); addUniqueParam(tp, rt); }

        ld u0 = dot(p - q, s) / ss, u1 = dot(p2 - q, s) / ss;
        if (u0 > u1) std::swap(u0, u1);
        ld lu = std::max<ld>(0, u0), ru = std::min<ld>(1, u1);
        if (lu <= ru + dedup_eps) { addUniqueParam(tq, lu); addUniqueParam(tq, ru); }
        return;
    }

    if (fast_abs(rxs) <= dedup_eps) return;

    ld t = cross(q - p, s) / rxs, u = qpxr / rxs;
    if (t >= -dedup_eps && t <= 1 + dedup_eps && u >= -dedup_eps && u <= 1 + dedup_eps) {
        addUniqueParam(tp, t); addUniqueParam(tq, u);
    }
}

struct UniformGrid {
    int nx = 0, ny = 0;
    ld minx = 0, miny = 0, dx = 1, dy = 1;
    vector<int> offset, items;
    bool ready = false;

    inline int id(int ix, int iy) const { return iy * nx + ix; }
    inline int clampX(ld x) const { return std::max(0, std::min((int)((x - minx) / dx), nx - 1)); }
    inline int clampY(ld y) const { return std::max(0, std::min((int)((y - miny) / dy), ny - 1)); }

    void init(const vector<PolyCell>& cells, const Box& b) {
        if (cells.empty()) return;
        int targetBins = std::max(4, (int)std::sqrt((ld)cells.size()) * 2 + 1);
        ld w = std::max<ld>(1e-6, b.maxx - b.minx), h = std::max<ld>(1e-6, b.maxy - b.miny);
        ld ratio = std::sqrt(w / h);
        nx = std::max(1, (int)std::round(std::sqrt((ld)targetBins) * ratio));
        ny = std::max(1, (int)std::round((ld)targetBins / nx));
        minx = b.minx; miny = b.miny; dx = w / nx; dy = h / ny;
        
        vector<int> bucketCount(nx * ny, 0);
        for (const auto& c : cells) {
            int x0 = clampX(c.box.minx), x1 = clampX(c.box.maxx);
            int y0 = clampY(c.box.miny), y1 = clampY(c.box.maxy);
            for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) bucketCount[id(x, y)]++;
        }
        offset.assign(nx * ny + 1, 0);
        for (int i = 0; i < nx * ny; ++i) offset[i + 1] = offset[i] + bucketCount[i];
        items.assign(offset.back(), -1);
        vector<int> cursor = offset;
        for (int i = 0; i < (int)cells.size(); ++i) {
            int x0 = clampX(cells[i].box.minx), x1 = clampX(cells[i].box.maxx);
            int y0 = clampY(cells[i].box.miny), y1 = clampY(cells[i].box.maxy);
            for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) items[cursor[id(x, y)]++] = i;
        }
        ready = true;
    }
};

struct BucketGrid {
    int nx = 0, ny = 0;
    ld minx = 0, miny = 0, dx = 1, dy = 1;
    vector<vector<int>> buckets;

    void init(const Box& b, int targetBins) {
        ld w = std::max<ld>(1e-6, b.maxx - b.minx), h = std::max<ld>(1e-6, b.maxy - b.miny);
        ld ratio = std::sqrt(w / h);
        nx = std::max(1, (int)std::round(std::sqrt((ld)targetBins) * ratio));
        ny = std::max(1, (int)std::round((ld)targetBins / nx));
        minx = b.minx; miny = b.miny; dx = w / nx; dy = h / ny;
        buckets.assign(nx * ny, {});
    }

    inline int clampX(ld x) const { return std::max(0, std::min((int)((x - minx) / dx), nx - 1)); }
    inline int clampY(ld y) const { return std::max(0, std::min((int)((y - miny) / dy), ny - 1)); }
    inline int id(int ix, int iy) const { return iy * nx + ix; }

    int addBox(const Box& b, int idx) {
        int x0 = clampX(b.minx), x1 = clampX(b.maxx);
        int y0 = clampY(b.miny), y1 = clampY(b.maxy);
        int refs = 0;
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) { buckets[id(x, y)].push_back(idx); ++refs; }
        }
        return refs;
    }
};

struct ConvexSolver {
    struct AxisData { ld axx = 0, axy = 0, right0 = 0, left0 = 0; };
    vector<AxisData> axes;
    Box boxA, boxB0;
    int extraDirections = 0;
    ld safetyMargin = 0;

    void configure(int extraDirs, ld margin) {
        extraDirections = std::max(0, extraDirs);
        safetyMargin = std::max<ld>(0, margin);
    }

    static Pt normalize(const Pt& v) {
        ld len = std::sqrt(std::max<ld>(0, norm2(v)));
        return len <= dedup_eps ? Pt{0, 0} : v / len;
    }

    static std::pair<ld, ld> project(const vector<Pt>& poly, const Pt& axis) {
        ld mn = dot(poly[0], axis), mx = mn;
        for (size_t i = 1; i < poly.size(); ++i) {
            ld t = dot(poly[i], axis);
            if (t < mn) mn = t; if (t > mx) mx = t;
        }
        return {mn, mx};
    }

    void build(const vector<Pt>& A, const vector<Pt>& B) {
        boxA = boxOf(A); boxB0 = boxOf(B);
        vector<Pt> candAxes;
        candAxes.reserve(A.size() + B.size() + (size_t)extraDirections);

        auto addAxis = [&](Pt ax) {
            ax = normalize(ax);
            if (norm2(ax) <= dedup_eps) return;
            bool dup = false;
            for (const auto& ex : candAxes) {
                if (fast_abs(cross(ex, ax)) <= dedup_eps && dot(ex, ax) > 0) { dup = true; break; }
            }
            if (!dup) candAxes.push_back(ax);
        };

        auto addAxes = [&](const vector<Pt>& poly) {
            int n = (int)poly.size();
            for (int i = 0; i < n; ++i) {
                Pt e = poly[(i + 1) % n] - poly[i];
                addAxis({-e.y, e.x});
            }
        };

        addAxes(A); addAxes(B);
        if (extraDirections > 0) {
            const ld pi = std::acos((ld)-1);
            for (int i = 0; i < extraDirections; ++i) {
                ld ang = pi * (ld)i / (ld)extraDirections;
                addAxis({std::cos(ang), std::sin(ang)});
            }
        }
        axes.clear(); axes.reserve(candAxes.size());
        for (const auto& ax : candAxes) {
            auto pa = project(A, ax), pb = project(B, ax);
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
            ld overlapRight = ad.right0 - ofs, overlapLeft = ad.left0 + ofs;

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

        if (safetyMargin > 0) {
            ld len2 = norm2(bestVector);
            if (len2 > dedup_eps) {
                ld len = std::sqrt(len2);
                bestVector = bestVector * ((len + safetyMargin) / len);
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
    vector<array<int, 9>> bucketSeedSegs;
    vector<unsigned char> bucketSeedCount;

    struct BVHNode { Box box; int l = -1, r = -1, start = 0, cnt = 0; };
    vector<int> segOrd;
    vector<BVHNode> segTree;
    int segRoot = -1;

    int pointInUnion(const Pt& q, ld eps = bound_eps) const {
        if (cells.empty() || !unionBox.contains(q, eps)) return 0;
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
        if (cells.empty() || !unionBox.contains(q, eps)) return 0;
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

    static Pt nearestPointOnSegment(const Pt& p, const Segment& s) {
        if (s.len2 <= dedup_eps) return s.a;
        ld t = dot(p - s.a, s.ab) / s.len2;
        if (t < 0) t = 0; else if (t > 1) t = 1;
        return s.a + s.ab * t;
    }

    static ld rectMinDist2(const Pt& q, const Box& b) {
        ld dx = 0, dy = 0;
        if (q.x < b.minx) dx = b.minx - q.x;
        else if (q.x > b.maxx) dx = q.x - b.maxx;
        if (q.y < b.miny) dy = b.miny - q.y;
        else if (q.y > b.maxy) dy = q.y - b.maxy;
        return dx * dx + dy * dy;
    }

    void collectSplitEdgeParams(vector<EdgeInfo>& edges, vector<vector<ld>>& params) const {
        edges.clear();
        edges.reserve(cells.size() * 5);

        for (int cid = 0; cid < (int)cells.size(); ++cid) {
            int n = (int)cells[cid].p.size();
            for (int i = 0; i < n; ++i) {
                Pt a = cells[cid].p[i], b = cells[cid].p[(i + 1) % n], e = b - a;
                ld len = std::sqrt(std::max<ld>(0, norm2(e)));
                if (len <= dedup_eps) continue;
                EdgeInfo info;
                info.a = a; info.b = b; info.outward = {e.y / len, -e.x / len};
                info.cellId = cid; info.box.add(a); info.box.add(b);
                edges.push_back(info);
            }
        }

        int E = (int)edges.size();
        params.assign(E, {});
        for (int i = 0; i < E; ++i) { params[i].push_back(0); params[i].push_back(1); }

        Box edgeBox;
        for (const auto& edge : edges) edgeBox = mergeBox(edgeBox, edge.box);

        auto processPair = [&](int i, int j) {
            if (edges[i].cellId == edges[j].cellId || !boxOverlap(edges[i].box, edges[j].box, dedup_eps)) return;
            segmentIntersectionParams(edges[i].a, edges[i].b, params[i], edges[j].a, edges[j].b, params[j]);
        };

        bool usedGrid = false;
        int edgeBins = std::max(4, (int)std::sqrt((ld)E) * 3 + 1);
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
                    for (int jj = ii + 1; jj < m; ++jj) {
                        int a = std::min(bucket[ii], bucket[jj]), b = std::max(bucket[ii], bucket[jj]);
                        pairKeys.push_back((std::uint64_t)(std::uint32_t)a << 32 | (std::uint32_t)b);
                    }
                }
            }

            std::sort(pairKeys.begin(), pairKeys.end());
            pairKeys.erase(std::unique(pairKeys.begin(), pairKeys.end()), pairKeys.end());
            for (std::uint64_t key : pairKeys) processPair((int)(key >> 32), (int)(key & 0xffffffffu));
            usedGrid = true;
        }

        if (!usedGrid) {
            vector<int> ord(E);
            std::iota(ord.begin(), ord.end(), 0);
            std::sort(ord.begin(), ord.end(), [&](int i, int j) {
                if (fast_abs(edges[i].box.minx - edges[j].box.minx) > dedup_eps) return edges[i].box.minx < edges[j].box.minx;
                return edges[i].box.miny < edges[j].box.miny;
            });

            for (int ii = 0; ii < E; ++ii) {
                for (int jj = ii + 1; jj < E; ++jj) {
                    if (edges[ord[jj]].box.minx > edges[ord[ii]].box.maxx + dedup_eps) break;
                    processPair(ord[ii], ord[jj]);
                }
            }
        }
    }

    vector<Segment> buildBoundarySegmentsOwnerProbe() const {
        if (cells.empty()) return {};

        vector<EdgeInfo> edges; vector<vector<ld>> params;
        collectSplitEdgeParams(edges, params);
        int E = (int)edges.size();
        if (E == 0) return {};

        vector<Segment> out; out.reserve(E * 2);

        ld diag = std::hypot(unionBox.maxx - unionBox.minx, unionBox.maxy - unionBox.miny);
        ld delta = std::min<ld>(1e-5, std::max<ld>(1e-8, diag * 1e-9));

        for (int i = 0; i < E; ++i) {
            auto& ts = params[i];
            std::sort(ts.begin(), ts.end());

            vector<ld> us; us.reserve(ts.size());
            for (ld t : ts) if (us.empty() || fast_abs(t - us.back()) > dedup_eps) us.push_back(t);

            Pt dir = edges[i].b - edges[i].a;
            for (int k = 0; k + 1 < (int)us.size(); ++k) {
                ld l = us[k], r = us[k + 1];
                if (r - l <= dedup_eps) continue;

                Pt s = edges[i].a + dir * l, t = edges[i].a + dir * r;
                Pt mid = (s + t) * 0.5;

                if (pointInUnion(mid, bound_eps) != 1) continue;
                if (pointInUnionExcept(mid, edges[i].cellId, bound_eps) == 2) continue;
                if (pointInUnionExcept(mid + edges[i].outward * delta, edges[i].cellId, bound_eps) != 0) continue;

                Segment seg;
                seg.a = s; seg.b = t; canonicalizeSegment(seg);
                out.push_back(seg);
            }
        }

        return out;
    }

    vector<Segment> buildBoundarySegmentsFilled() const {
        if (cells.empty()) return {};

        vector<EdgeInfo> edges; vector<vector<ld>> params;
        collectSplitEdgeParams(edges, params);
        int E = (int)edges.size();
        if (E == 0) return {};

        vector<Segment> atoms; atoms.reserve(E * 2);

        for (int i = 0; i < E; ++i) {
            auto& ts = params[i];
            std::sort(ts.begin(), ts.end());

            vector<ld> us; us.reserve(ts.size());
            for (ld t : ts) if (us.empty() || fast_abs(t - us.back()) > dedup_eps) us.push_back(t);

            Pt dir = edges[i].b - edges[i].a;
            for (int k = 0; k + 1 < (int)us.size(); ++k) {
                ld l = us[k], r = us[k + 1];
                if (r - l <= dedup_eps) continue;

                Segment seg;
                seg.a = edges[i].a + dir * l; seg.b = edges[i].a + dir * r;
                if (dist2(seg.a, seg.b) <= dedup_eps * dedup_eps) continue;
                canonicalizeSegment(seg);
                atoms.push_back(seg);
            }
        }

        if (atoms.empty()) return {};

        std::sort(atoms.begin(), atoms.end(), segmentLess);
        atoms.erase(std::unique(atoms.begin(), atoms.end(), sameSegment), atoms.end());

        vector<Segment> out; out.reserve(atoms.size());

        ld diag = std::hypot(unionBox.maxx - unionBox.minx, unionBox.maxy - unionBox.miny);
        ld delta = std::min<ld>(1e-5, std::max<ld>(1e-8, diag * 1e-9));

        auto sideState = [&](const Pt& mid, const Pt& normal, ld sign) {
            static constexpr array<ld, 6> scales = {1.0, 0.5, 2.0, 0.25, 4.0, 8.0};
            for (ld scale : scales) {
                int st = pointInUnion(mid + normal * (sign * delta * scale), sep_eps);
                if (st != 1) return st;
            }
            return 1;
        };

        for (const auto& seg : atoms) {
            Pt d = seg.b - seg.a;
            ld len = std::sqrt(std::max<ld>(0, norm2(d)));
            if (len <= dedup_eps) continue;

            Pt mid = (seg.a + seg.b) * 0.5;
            if (pointInUnion(mid, bound_eps) == 0) continue;

            Pt n = {-d.y / len, d.x / len};
            int leftState = sideState(mid, n, 1.0), rightState = sideState(mid, n, -1.0);
            if ((leftState == 2 && rightState == 0) || (leftState == 0 && rightState == 2)) out.push_back(seg);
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
            for (int i = l; i < r; ++i) { b.add(boundary[segOrd[i]].a); b.add(boundary[segOrd[i]].b); }
            segTree[id].box = b; segTree[id].start = l; segTree[id].cnt = r - l;
            return id;
        }

        Box whole;
        for (int i = l; i < r; ++i) { whole.add(boundary[segOrd[i]].a); whole.add(boundary[segOrd[i]].b); }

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

        int L = buildSegBVH(l, m), R = buildSegBVH(m, r);
        segTree[id].l = L; segTree[id].r = R;
        segTree[id].box = mergeBox(segTree[L].box, segTree[R].box);
        return id;
    }

    void buildSegBVHIndex() {
        segOrd.resize(boundary.size());
        std::iota(segOrd.begin(), segOrd.end(), 0);
        segTree.clear(); segTree.reserve(boundary.size() * 2 + 1);
        segRoot = boundary.empty() ? -1 : buildSegBVH(0, (int)boundary.size());
    }

    void buildBucketStates() {
        if (!cellGrid.ready) { bucketState.clear(); return; }

        const int totalBuckets = cellGrid.nx * cellGrid.ny;
        bucketState.assign(totalBuckets, 0);

        for (const auto& seg : boundary) {
            int x0 = cellGrid.clampX(seg.box.minx), x1 = cellGrid.clampX(seg.box.maxx);
            int y0 = cellGrid.clampY(seg.box.miny), y1 = cellGrid.clampY(seg.box.maxy);
            for (int y = y0; y <= y1; ++y) {
                for (int x = x0; x <= x1; ++x) bucketState[cellGrid.id(x, y)] = 1;
            }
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
                if (d2 < best) { best = d2; bestSeg = segId; }
            }
            return;
        }

        ld dl = rectMinDist2(q, segTree[nd.l].box), dr = rectMinDist2(q, segTree[nd.r].box);
        if (dl < dr) {
            if (dl <= best) nearestBoundarySeedDfs(nd.l, q, best, bestSeg);
            if (dr <= best) nearestBoundarySeedDfs(nd.r, q, best, bestSeg);
        } else {
            if (dr <= best) nearestBoundarySeedDfs(nd.r, q, best, bestSeg);
            if (dl <= best) nearestBoundarySeedDfs(nd.l, q, best, bestSeg);
        }
    }

    void buildBucketSeeds() {
        if (!cellGrid.ready || boundary.empty() || segRoot == -1) {
            bucketSeedSegs.clear(); bucketSeedCount.clear(); return;
        }

        int totalBuckets = cellGrid.nx * cellGrid.ny;
        bucketSeedSegs.assign(totalBuckets, {}); bucketSeedCount.assign(totalBuckets, 0);
        static constexpr array<ld, 9> sx = {0.0, 0.5, 1.0, 0.0, 0.5, 1.0, 0.0, 0.5, 1.0};
        static constexpr array<ld, 9> sy = {0.0, 0.0, 0.0, 0.5, 0.5, 0.5, 1.0, 1.0, 1.0};

        for (int y = 0; y < cellGrid.ny; ++y) {
            for (int x = 0; x < cellGrid.nx; ++x) {
                int bid = cellGrid.id(x, y);
                if (!bucketState.empty() && bucketState[bid] == 0) continue;

                ld x0 = cellGrid.minx + x * cellGrid.dx, y0 = cellGrid.miny + y * cellGrid.dy;
                array<int, 9> seeds; seeds.fill(-1); int count = 0;
                for (int k = 0; k < 9; ++k) {
                    ld best = std::numeric_limits<ld>::infinity(); int bestSeg = -1;
                    Pt probe{x0 + sx[k] * cellGrid.dx, y0 + sy[k] * cellGrid.dy};
                    nearestBoundarySeedDfs(segRoot, probe, best, bestSeg);
                    if (bestSeg < 0 && !boundary.empty()) bestSeg = 0;
                    bool seen = false;
                    for (int t = 0; t < count; ++t) {
                        if (seeds[t] == bestSeg) { seen = true; break; }
                    }
                    if (!seen && bestSeg >= 0) seeds[count++] = bestSeg;
                }
                bucketSeedSegs[bid] = seeds; bucketSeedCount[bid] = (unsigned char)count;
            }
        }
    }

    int queryUnionState(const Pt& q) const {
        if (cells.empty() || !unionBox.contains(q, bound_eps)) return 0;
        if (cellGrid.ready && !bucketState.empty()) {
            int id = cellGrid.id(cellGrid.clampX(q.x), cellGrid.clampY(q.y));
            unsigned char st = bucketState[id];
            if (st == 0 || st == 2) return st;
        }
        return pointInUnion(q, bound_eps);
    }

    void nearestBoundaryDfs(int u, const Pt& q, ld& best, Pt& bestp) const {
        const BVHNode& nd = segTree[u];
        if (rectMinDist2(q, nd.box) > best + 1e-18) return;

        if (nd.cnt > 0) {
            for (int i = 0; i < nd.cnt; ++i) {
                const Segment& s = boundary[segOrd[nd.start + i]];
                Pt cand = nearestPointOnSegment(q, s);
                ld d2 = dist2(q, cand);
                if (d2 < best) { best = d2; bestp = cand; }
            }
            return;
        }

        ld dl = rectMinDist2(q, segTree[nd.l].box), dr = rectMinDist2(q, segTree[nd.r].box);
        if (dl < dr) {
            if (dl <= best) nearestBoundaryDfs(nd.l, q, best, bestp);
            if (dr <= best) nearestBoundaryDfs(nd.r, q, best, bestp);
        } else {
            if (dr <= best) nearestBoundaryDfs(nd.r, q, best, bestp);
            if (dl <= best) nearestBoundaryDfs(nd.l, q, best, bestp);
        }
    }

    Pt nearestBoundaryVector(const Pt& q) const {
        ld best = std::numeric_limits<ld>::infinity(); Pt bestp{0, 0};

        if (cellGrid.ready && !bucketSeedCount.empty()) {
            int bid = cellGrid.id(cellGrid.clampX(q.x), cellGrid.clampY(q.y));
            for (int i = 0; i < bucketSeedCount[bid]; ++i) {
                int seedId = bucketSeedSegs[bid][i];
                if (seedId < 0) continue;
                Pt cand = nearestPointOnSegment(q, boundary[seedId]);
                ld d2 = dist2(q, cand);
                if (d2 < best) { best = d2; bestp = cand; }
            }
        }

        if (segRoot != -1) {
            nearestBoundaryDfs(segRoot, q, best, bestp);
        } else {
            for (const auto& seg : boundary) {
                Pt cand = nearestPointOnSegment(q, seg);
                ld d2 = dist2(q, cand);
                if (d2 < best) { best = d2; bestp = cand; }
            }
        }
        return bestp - q;
    }

    void buildFromParts(const vector<vector<Pt>>& partsA, const vector<vector<Pt>>& partsB) {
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
            unionBox.add({c.box.minx, c.box.miny}); unionBox.add({c.box.maxx, c.box.maxy});
        }
        if (cells.empty()) {
            unionBox.minx = unionBox.miny = unionBox.maxx = unionBox.maxy = 0;
            bucketSeedSegs.clear(); bucketSeedCount.clear();
        }

        cellGrid.init(cells, unionBox);

        boundary = buildBoundarySegments();
        buildBucketStates();
        buildSegBVHIndex();
        buildBucketSeeds();
    }

    void build(const vector<Pt>& A, const vector<Pt>& B) {
        buildFromParts(buildConvexParts(A), buildConvexParts(B));
    }

    Pt solve(const Pt& q) const {
        if (queryUnionState(q) != 2) return {0, 0};
        Pt ans = inflateVector(nearestBoundaryVector(q), 2e-5);
        if (fast_abs(ans.x) < 5e-13) ans.x = 0;
        if (fast_abs(ans.y) < 5e-13) ans.y = 0;
        return ans;
    }
};

struct ConvexRegionSolver {
    vector<Pt> region;
    vector<Segment> boundary;
    Box box;
    ld safetyMargin = 0;

    struct BVHNode { Box box; int l = -1, r = -1, start = 0, cnt = 0; };
    vector<int> segOrd;
    vector<BVHNode> segTree;
    int segRoot = -1;

    static Pt nearestPointOnSegment(const Pt& p, const Segment& s) {
        if (s.len2 <= dedup_eps) return s.a;
        ld t = dot(p - s.a, s.ab) / s.len2;
        if (t < 0) t = 0;
        else if (t > 1) t = 1;
        return s.a + s.ab * t;
    }

    static ld rectMinDist2(const Pt& q, const Box& b) {
        ld dx = 0, dy = 0;
        if (q.x < b.minx) dx = b.minx - q.x;
        else if (q.x > b.maxx) dx = q.x - b.maxx;
        if (q.y < b.miny) dy = b.miny - q.y;
        else if (q.y > b.maxy) dy = q.y - b.maxy;
        return dx * dx + dy * dy;
    }

    int buildSegBVH(int l, int r) {
        int id = (int)segTree.size();
        segTree.push_back({});

        if (r - l <= 8) {
            Box b;
            for (int i = l; i < r; ++i) {
                b.add(boundary[segOrd[i]].a);
                b.add(boundary[segOrd[i]].b);
            }
            segTree[id].box = b;
            segTree[id].start = l;
            segTree[id].cnt = r - l;
            return id;
        }

        Box whole;
        for (int i = l; i < r; ++i) {
            whole.add(boundary[segOrd[i]].a);
            whole.add(boundary[segOrd[i]].b);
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

        int L = buildSegBVH(l, m), R = buildSegBVH(m, r);
        segTree[id].l = L;
        segTree[id].r = R;
        segTree[id].box = mergeBox(segTree[L].box, segTree[R].box);
        return id;
    }

    void buildBoundaryIndex() {
        boundary.clear();
        box = Box();
        segOrd.clear();
        segTree.clear();
        segRoot = -1;

        if (region.size() < 3) {
            box.minx = box.maxx = box.miny = box.maxy = 0;
            return;
        }

        boundary.reserve(region.size());
        for (const auto& p : region) box.add(p);
        for (int i = 0; i < (int)region.size(); ++i) {
            Segment seg;
            seg.a = region[i];
            seg.b = region[(i + 1) % region.size()];
            canonicalizeSegment(seg);
            if (seg.len2 > dedup_eps) boundary.push_back(seg);
        }

        segOrd.resize(boundary.size());
        std::iota(segOrd.begin(), segOrd.end(), 0);
        segTree.reserve(boundary.size() * 2 + 1);
        segRoot = boundary.empty() ? -1 : buildSegBVH(0, (int)boundary.size());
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

        ld dl = rectMinDist2(q, segTree[nd.l].box), dr = rectMinDist2(q, segTree[nd.r].box);
        if (dl < dr) {
            if (dl <= best) nearestBoundaryDfs(nd.l, q, best, bestp);
            if (dr <= best) nearestBoundaryDfs(nd.r, q, best, bestp);
        } else {
            if (dr <= best) nearestBoundaryDfs(nd.r, q, best, bestp);
            if (dl <= best) nearestBoundaryDfs(nd.l, q, best, bestp);
        }
    }

    void build(vector<Pt> A, vector<Pt> B, ld margin) {
        safetyMargin = std::max<ld>(0, margin);
        A = normalizeConvexPolygon(std::move(A));
        B = normalizeConvexPolygon(std::move(B));
        for (auto& p : B) {
            p.x = -p.x;
            p.y = -p.y;
        }
        region = convexMinkowskiSum(std::move(A), std::move(B));
        buildBoundaryIndex();
    }

    int pointState(const Pt& q) const {
        if (region.size() < 3 || !box.contains(q, bound_eps)) return 0;
        return pointInConvexPolygonLog(region, q, bound_eps);
    }

    Pt nearestBoundaryVector(const Pt& q) const {
        ld best = std::numeric_limits<ld>::infinity();
        Pt bestp{0, 0};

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

    Pt solve(const Pt& q) const {
        if (pointState(q) != 2) return {0, 0};
        Pt ans = inflateVector(nearestBoundaryVector(q), safetyMargin);
        if (fast_abs(ans.x) < 5e-13) ans.x = 0;
        if (fast_abs(ans.y) < 5e-13) ans.y = 0;
        return ans;
    }
};

struct PolyPointLocator {
    vector<Pt> poly;
    Box box;
    int ny = 0;
    ld miny = 0, dy = 1;
    vector<vector<int>> buckets;
    Pt interior{0, 0};

    inline int clampY(ld y) const {
        return std::max(0, std::min((int)((y - miny) / dy), ny - 1));
    }

    int pointState(const Pt& q) const {
        if (poly.empty() || !box.contains(q, bound_eps)) return 0;
        int bid = clampY(q.y);
        bool inside = false;

        for (int ei : buckets[bid]) {
            const Pt& a = poly[ei];
            const Pt& b = poly[(ei + 1) % poly.size()];
            if (pointOnSegmentInclusive(q, a, b, bound_eps)) return 1;

            bool upA = a.y > q.y;
            bool upB = b.y > q.y;
            if (upA == upB) continue;

            ld xcross = a.x + (b.x - a.x) * ((q.y - a.y) / (b.y - a.y));
            if (xcross > q.x + bound_eps) inside = !inside;
        }
        return inside ? 2 : 0;
    }

    void build(const vector<Pt>& src) {
        poly = src;
        box = boxOf(poly);
        ld h = std::max<ld>(1e-6, box.maxy - box.miny);
        ny = std::max(16, (int)std::sqrt((ld)poly.size()) * 4 + 1);
        miny = box.miny;
        dy = h / ny;
        buckets.assign(ny, {});

        for (int i = 0; i < (int)poly.size(); ++i) {
            const Pt& a = poly[i];
            const Pt& b = poly[(i + 1) % poly.size()];
            int y0 = clampY(std::min(a.y, b.y));
            int y1 = clampY(std::max(a.y, b.y));
            for (int y = y0; y <= y1; ++y) buckets[y].push_back(i);
        }

        ld diag = std::hypot(box.maxx - box.minx, box.maxy - box.miny);
        for (int i = 0; i < (int)poly.size(); ++i) {
            const Pt& a = poly[i];
            const Pt& b = poly[(i + 1) % poly.size()];
            Pt e = b - a;
            ld len = std::sqrt(std::max<ld>(0, norm2(e)));
            if (len <= dedup_eps) continue;

            Pt mid = (a + b) * 0.5;
            Pt inward{-e.y / len, e.x / len};
            ld delta = std::max<ld>(1e-8, std::min<ld>(len * 1e-5, std::max<ld>(1e-8, diag * 1e-8)));
            Pt cand = mid + inward * delta;
            if (pointState(cand) == 2) {
                interior = cand;
                return;
            }
        }

        ld cx = 0, cy = 0;
        for (const auto& p : poly) {
            cx += p.x;
            cy += p.y;
        }
        Pt centroid{cx / poly.size(), cy / poly.size()};
        if (pointState(centroid) == 2) {
            interior = centroid;
            return;
        }

        interior = poly[0];
    }
};

struct PolyEdgeBVH {
    struct Node { Box box; int l = -1, r = -1, start = 0, cnt = 0; };

    vector<Segment> segs;
    vector<int> ord;
    vector<Node> tree;
    int root = -1;
    Box box;

    static bool properIntersect(const Pt& a, const Pt& b, const Pt& c, const Pt& d) {
        ld c1 = cross(a, b, c), c2 = cross(a, b, d);
        ld c3 = cross(c, d, a), c4 = cross(c, d, b);
        return (((c1 > sep_eps && c2 < -sep_eps) || (c1 < -sep_eps && c2 > sep_eps)) &&
                ((c3 > sep_eps && c4 < -sep_eps) || (c3 < -sep_eps && c4 > sep_eps)));
    }

    int buildNode(int l, int r) {
        int id = (int)tree.size();
        tree.push_back({});

        if (r - l <= 8) {
            Box b;
            for (int i = l; i < r; ++i) {
                b.add(segs[ord[i]].a);
                b.add(segs[ord[i]].b);
            }
            tree[id].box = b;
            tree[id].start = l;
            tree[id].cnt = r - l;
            return id;
        }

        Box whole;
        for (int i = l; i < r; ++i) {
            whole.add(segs[ord[i]].a);
            whole.add(segs[ord[i]].b);
        }

        bool splitX = (whole.maxx - whole.minx) >= (whole.maxy - whole.miny);
        int m = (l + r) >> 1;
        std::nth_element(ord.begin() + l, ord.begin() + m, ord.begin() + r, [&](int i, int j) {
            ld ci = splitX ? segs[i].cx : segs[i].cy;
            ld cj = splitX ? segs[j].cx : segs[j].cy;
            if (fast_abs(ci - cj) > dedup_eps) return ci < cj;
            ld di = splitX ? segs[i].cy : segs[i].cx;
            ld dj = splitX ? segs[j].cy : segs[j].cx;
            return di < dj;
        });

        int L = buildNode(l, m), R = buildNode(m, r);
        tree[id].l = L;
        tree[id].r = R;
        tree[id].box = mergeBox(tree[L].box, tree[R].box);
        return id;
    }

    void build(const vector<Pt>& poly) {
        segs.clear();
        segs.reserve(poly.size());
        box = Box();
        for (int i = 0; i < (int)poly.size(); ++i) {
            Segment seg;
            seg.a = poly[i];
            seg.b = poly[(i + 1) % poly.size()];
            seg.ab = seg.b - seg.a;
            seg.len2 = norm2(seg.ab);
            seg.cx = seg.a.x + seg.b.x;
            seg.cy = seg.a.y + seg.b.y;
            seg.box = Box();
            seg.box.add(seg.a);
            seg.box.add(seg.b);
            segs.push_back(seg);
            box.add(seg.a);
            box.add(seg.b);
        }
        ord.resize(segs.size());
        std::iota(ord.begin(), ord.end(), 0);
        tree.clear();
        tree.reserve(segs.size() * 2 + 1);
        root = segs.empty() ? -1 : buildNode(0, (int)segs.size());
    }

    bool hasProperIntersectionDfs(int ua, const PolyEdgeBVH& other, int ub, const Pt& shift) const {
        const Node& a = tree[ua];
        const Node& b = other.tree[ub];
        if (!boxOverlapShifted(a.box, b.box, shift, bound_eps)) return false;

        if (a.cnt > 0 && b.cnt > 0) {
            for (int ia = 0; ia < a.cnt; ++ia) {
                const Segment& sa = segs[ord[a.start + ia]];
                for (int ib = 0; ib < b.cnt; ++ib) {
                    const Segment& sb0 = other.segs[other.ord[b.start + ib]];
                    Pt c = sb0.a + shift;
                    Pt d = sb0.b + shift;
                    if (properIntersect(sa.a, sa.b, c, d)) return true;
                }
            }
            return false;
        }

        if (a.cnt > 0) {
            return hasProperIntersectionDfs(ua, other, b.l, shift) ||
                   hasProperIntersectionDfs(ua, other, b.r, shift);
        }
        if (b.cnt > 0) {
            return hasProperIntersectionDfs(a.l, other, ub, shift) ||
                   hasProperIntersectionDfs(a.r, other, ub, shift);
        }

        ld areaA = (a.box.maxx - a.box.minx) * (a.box.maxy - a.box.miny);
        ld areaB = (b.box.maxx - b.box.minx) * (b.box.maxy - b.box.miny);
        if (areaA >= areaB) {
            return hasProperIntersectionDfs(a.l, other, ub, shift) ||
                   hasProperIntersectionDfs(a.r, other, ub, shift);
        }
        return hasProperIntersectionDfs(ua, other, b.l, shift) ||
               hasProperIntersectionDfs(ua, other, b.r, shift);
    }

    bool hasProperIntersection(const PolyEdgeBVH& other, const Pt& shift) const {
        if (root == -1 || other.root == -1) return false;
        if (!boxOverlapShifted(box, other.box, shift, bound_eps)) return false;
        return hasProperIntersectionDfs(root, other, other.root, shift);
    }
};

struct PolygonOverlapOracle {
    Box boxA, boxB;
    PolyEdgeBVH edgesA, edgesB;
    PolyPointLocator locA, locB;

    void build(const vector<Pt>& A, const vector<Pt>& B) {
        boxA = boxOf(A);
        boxB = boxOf(B);
        edgesA.build(A);
        edgesB.build(B);
        locA.build(A);
        locB.build(B);
    }

    bool overlaps(const Pt& shift) const {
        if (!boxOverlap(boxA, shiftBox(boxB, shift), bound_eps)) return false;
        if (edgesA.hasProperIntersection(edgesB, shift)) return true;
        if (locA.pointState(locB.interior + shift) == 2) return true;
        if (locB.pointState(locA.interior - shift) == 2) return true;
        return false;
    }
};

struct LargeSolver {
    ConvexSolver approx;
    ConvexRegionSolver hull;
    PolygonOverlapOracle oracle;

    static Pt cleanAnswer(Pt ans) {
        if (fast_abs(ans.x) < 5e-13) ans.x = 0;
        if (fast_abs(ans.y) < 5e-13) ans.y = 0;
        return ans;
    }

    bool refineDirection(const Pt& q, const Pt& base, ld loWhenValid, ld hiCap, Pt& out) const {
        ld len2 = norm2(base);
        if (len2 <= dedup_eps) return false;

        ld hi = std::sqrt(len2);
        Pt dir = base / hi;
        bool valid = !oracle.overlaps(q + dir * hi);
        ld lo = valid ? std::max<ld>(0, loWhenValid) : hi;
        Pt fallback{0, 0};
        bool haveFallback = false;
        if (valid) {
            fallback = cleanAnswer(inflateVector(dir * hi, 2e-5));
            haveFallback = !oracle.overlaps(q + fallback);
        }

        if (!valid) {
            hiCap = std::max(hiCap, hi);
            for (int rep = 0; rep < 6 && !valid && hi + 1e-12 < hiCap; ++rep) {
                ld nxt = std::min(hiCap, hi * 1.5 + 1e-12);
                if (nxt <= hi + 1e-12) break;
                hi = nxt;
                valid = !oracle.overlaps(q + dir * hi);
            }
            if (!valid) return false;
            fallback = cleanAnswer(inflateVector(dir * hi, 2e-5));
            haveFallback = !oracle.overlaps(q + fallback);
        }

        for (int it = 0; it < 18; ++it) {
            ld mid = (lo + hi) * 0.5;
            Pt probe = dir * mid;
            if (oracle.overlaps(q + probe)) lo = mid;
            else hi = mid;
        }

        Pt ans = inflateVector(dir * hi, 2e-5);
        if (oracle.overlaps(q + ans)) {
            if (haveFallback) {
                out = fallback;
                return true;
            }
            return false;
        }
        out = cleanAnswer(ans);
        return true;
    }

    void build(const vector<Pt>& A, const vector<Pt>& B) {
        approx.configure(128, 0);
        approx.build(A, B);
        hull.build(convexHull(A), convexHull(B), 2e-5);
        oracle.build(A, B);
    }

    Pt solve(const Pt& q) const {
        if (!oracle.overlaps(q)) return {0, 0};

        Pt hullAns = hull.solve(q);
        if (norm2(hullAns) <= dedup_eps) return {0, 0};
        ld hullLen = std::sqrt(std::max<ld>(0, norm2(hullAns)));

        Pt best = hullAns;
        Pt refined;
        if (refineDirection(q, hullAns, 0, hullLen, refined)) best = refined;

        Pt cand = approx.solve(q);
        if (norm2(cand) > dedup_eps) {
            Pt improved;
            ld cap = std::max<ld>(hullLen * 4 + 1e-4, std::sqrt(norm2(cand)));
            if (refineDirection(q, cand, 0, cap, improved) && norm2(improved) + 1e-18 < norm2(best)) {
                best = improved;
            }
        }

        return cleanAnswer(best);
    }
};

// 核心优化 3：抛弃沉重的 unordered_map，手写 O(1) 无内存碎片高速缓存表
class FastCache {
    struct Entry { std::uint64_t kx, ky; Pt v; bool full = false; };
    vector<Entry> table;
    size_t mask = 0;

public:
    void init(size_t min_cap) {
        size_t cap = 1;
        while (cap < min_cap * 3) cap <<= 1;  // 留出 3 倍空间，保证极低哈希冲突率
        table.assign(cap, Entry{});
        mask = cap - 1;
    }

    bool lookup(ld x, ld y, Pt& out) const {
        if (table.empty()) return false;
        std::uint64_t kx, ky;
        std::memcpy(&kx, &x, 8); std::memcpy(&ky, &y, 8);
        size_t idx = (kx ^ (ky << 1) ^ (ky >> 1)) & mask;
        while (table[idx].full) {
            if (table[idx].kx == kx && table[idx].ky == ky) {
                out = table[idx].v;
                return true;
            }
            idx = (idx + 1) & mask;
        }
        return false;
    }

    void insert(ld x, ld y, const Pt& ans) {
        if (table.empty()) return;
        std::uint64_t kx, ky;
        std::memcpy(&kx, &x, 8); std::memcpy(&ky, &y, 8);
        size_t idx = (kx ^ (ky << 1) ^ (ky >> 1)) & mask;
        while (table[idx].full) {
            if (table[idx].kx == kx && table[idx].ky == ky) return;
            idx = (idx + 1) & mask;
        }
        table[idx] = {kx, ky, ans, true};
    }
};

struct Solver {
    bool convexMode = false;
    bool largeMode = false;
    ConvexRegionSolver convex;
    LargeSolver large;
    GeneralSolver general;
    mutable FastCache queryCache;

    static bool shouldUseLargeFromParts(const vector<vector<Pt>>& partsA, const vector<vector<Pt>>& partsB) {
        long long partProduct = (long long)partsA.size() * (long long)partsB.size();
        long long totalVertA = 0, totalVertB = 0;
        for (const auto& p : partsA) totalVertA += (long long)p.size();
        for (const auto& p : partsB) totalVertB += (long long)p.size();
        long long workEstimate = totalVertA * totalVertB;

        return partProduct > 20000 || workEstimate > 600000;
    }

    void build(vector<Pt> A, vector<Pt> B) {
        A = cleanPolygon(A); B = cleanPolygon(B);
        if (polygonArea2(A) < 0) std::reverse(A.begin(), A.end());
        if (polygonArea2(B) < 0) std::reverse(B.begin(), B.end());

        convexMode = isConvexCCW(A) && isConvexCCW(B);
        largeMode = false;

        if (convexMode) {
            convex.build(A, B, 2e-5);
            return;
        }

        auto partsA = buildConvexParts(A);
        auto partsB = buildConvexParts(B);
        if (shouldUseLargeFromParts(partsA, partsB)) {
            largeMode = true;
            large.build(A, B);
            return;
        }

        general.buildFromParts(partsA, partsB);
    }

    void initCache(int queriesCount) {
        queryCache.init(queriesCount);
    }

    Pt solve(const Pt& q) const {
        Pt cachedAns;
        if (queryCache.lookup(q.x, q.y, cachedAns)) return cachedAns;

        Pt result;
        if (convexMode) result = convex.solve(q);
        else if (largeMode) result = large.solve(q);
        else result = general.solve(q);
        queryCache.insert(q.x, q.y, result);
        return result;
    }
};

int main() {
    std::ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n1 = 0, n2 = 0;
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
        cout << "OK\n"; cout.flush();
        if (!(cin >> m)) return 0;
    } else {
        try { m = std::stoi(tok); } catch (...) { return 0; }
        solver.build(A, B);
    }

    // 初始化 O(1) 高速纯位运算缓存表
    solver.initCache(m);

    string out;
    out.reserve((size_t)m * 32 + 32);
    out += std::to_string(m);
    out.push_back('\n');
    for (int i = 0; i < m; ++i) {
        Pt q;
        if (!(cin >> q.x >> q.y)) return 0;
        Pt ans = solver.solve(q);
        
        appendFixed5(out, ans.x);
        out.push_back(' ');
        appendFixed5(out, ans.y);
        out.push_back('\n');
    }

    if (interactive) {
        string ok2;
        if (!(cin >> ok2) || ok2 != "OK") return 0;
    }
    out += "OK\n";

    cout.write(out.data(), (std::streamsize)out.size());
    if (interactive) cout.flush();
    return 0;
}
