#pragma GCC optimize("O3,unroll-loops")

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <numeric>
#include <string>
#include <vector>

using std::array;
using std::cerr;
using std::cin;
using std::cout;
using std::size_t;
using std::string;
using std::vector;

using ld = double;

#if defined(_WIN32) && !defined(getchar_unlocked)
#define getchar_unlocked getchar
#endif

static constexpr ld dedup_eps = 1e-12;
static constexpr ld sep_eps = 1e-10;
static constexpr ld bound_eps = 5e-10;

#ifndef HUAWEI_ROUTE_SMALL_TRI_CAP
#define HUAWEI_ROUTE_SMALL_TRI_CAP 9000LL
#endif
#ifndef HUAWEI_ROUTE_SMALL_VERTEX_CAP
#define HUAWEI_ROUTE_SMALL_VERTEX_CAP 12000LL
#endif
#ifndef HUAWEI_ROUTE_HARD_TRI_CAP
#define HUAWEI_ROUTE_HARD_TRI_CAP 22000LL
#endif
#ifndef HUAWEI_ROUTE_HARD_VERTEX_CAP
#define HUAWEI_ROUTE_HARD_VERTEX_CAP 28000LL
#endif
#ifndef HUAWEI_ROUTE_HARD_REFLEX_CAP
#define HUAWEI_ROUTE_HARD_REFLEX_CAP 2500LL
#endif
#ifndef HUAWEI_ROUTE_ESCAPE_TRI_CAP
#define HUAWEI_ROUTE_ESCAPE_TRI_CAP 17000LL
#endif
#ifndef HUAWEI_ROUTE_ESCAPE_VERTEX_CAP
#define HUAWEI_ROUTE_ESCAPE_VERTEX_CAP 21000LL
#endif
#ifndef HUAWEI_ROUTE_ESCAPE_REFLEX_CAP
#define HUAWEI_ROUTE_ESCAPE_REFLEX_CAP 900LL
#endif
#ifndef HUAWEI_ROUTE_ESCAPE_HULL_CAP
#define HUAWEI_ROUTE_ESCAPE_HULL_CAP 5000LL
#endif
#ifndef HUAWEI_ROUTE_ESCAPE_FILL_MIN
#define HUAWEI_ROUTE_ESCAPE_FILL_MIN 0.72
#endif
#ifndef HUAWEI_ROUTE_ESCAPE_FILL_PRODUCT
#define HUAWEI_ROUTE_ESCAPE_FILL_PRODUCT 0.60
#endif

#ifndef HUAWEI_SIGNATURE_QUANT
#define HUAWEI_SIGNATURE_QUANT 1e-9
#endif
#ifndef HUAWEI_AREA_TOL_SCALE
#define HUAWEI_AREA_TOL_SCALE 1e-9
#endif

#ifndef HUAWEI_CELL_GRID_SCALE
#define HUAWEI_CELL_GRID_SCALE 2
#endif
#ifndef HUAWEI_CELL_GRID_BIAS
#define HUAWEI_CELL_GRID_BIAS 1
#endif
#ifndef HUAWEI_EDGE_GRID_SCALE
#define HUAWEI_EDGE_GRID_SCALE 2
#endif
#ifndef HUAWEI_EDGE_GRID_BIAS
#define HUAWEI_EDGE_GRID_BIAS 1
#endif
#ifndef HUAWEI_EDGE_GRID_REF_MIN
#define HUAWEI_EDGE_GRID_REF_MIN 50000LL
#endif
#ifndef HUAWEI_EDGE_GRID_REF_FACTOR
#define HUAWEI_EDGE_GRID_REF_FACTOR 12LL
#endif

#ifndef HUAWEI_BVH_LEAF_SIZE
#define HUAWEI_BVH_LEAF_SIZE 8
#endif
#ifndef HUAWEI_INTERIOR_SEED_COUNT
#define HUAWEI_INTERIOR_SEED_COUNT 9
#endif
#ifndef HUAWEI_ENABLE_STDERR_DIAG
#define HUAWEI_ENABLE_STDERR_DIAG 0
#endif

static constexpr long long route_small_tri_cap = HUAWEI_ROUTE_SMALL_TRI_CAP;
static constexpr long long route_small_vertex_cap = HUAWEI_ROUTE_SMALL_VERTEX_CAP;
static constexpr long long route_hard_tri_cap = HUAWEI_ROUTE_HARD_TRI_CAP;
static constexpr long long route_hard_vertex_cap = HUAWEI_ROUTE_HARD_VERTEX_CAP;
static constexpr long long route_hard_reflex_cap = HUAWEI_ROUTE_HARD_REFLEX_CAP;
static constexpr long long route_escape_tri_cap = HUAWEI_ROUTE_ESCAPE_TRI_CAP;
static constexpr long long route_escape_vertex_cap = HUAWEI_ROUTE_ESCAPE_VERTEX_CAP;
static constexpr long long route_escape_reflex_cap = HUAWEI_ROUTE_ESCAPE_REFLEX_CAP;
static constexpr long long route_escape_hull_cap = HUAWEI_ROUTE_ESCAPE_HULL_CAP;
static constexpr ld route_escape_fill_min = HUAWEI_ROUTE_ESCAPE_FILL_MIN;
static constexpr ld route_escape_fill_product = HUAWEI_ROUTE_ESCAPE_FILL_PRODUCT;

static constexpr ld signature_quant = HUAWEI_SIGNATURE_QUANT;
static constexpr ld area_tol_scale = HUAWEI_AREA_TOL_SCALE;

static constexpr int cell_grid_scale = HUAWEI_CELL_GRID_SCALE;
static constexpr int cell_grid_bias = HUAWEI_CELL_GRID_BIAS;
static constexpr int edge_grid_scale = HUAWEI_EDGE_GRID_SCALE;
static constexpr int edge_grid_bias = HUAWEI_EDGE_GRID_BIAS;
static constexpr long long edge_grid_ref_min = HUAWEI_EDGE_GRID_REF_MIN;
static constexpr long long edge_grid_ref_factor = HUAWEI_EDGE_GRID_REF_FACTOR;

static constexpr int bvh_leaf_size = HUAWEI_BVH_LEAF_SIZE;
static constexpr int interior_seed_count = HUAWEI_INTERIOR_SEED_COUNT;
static constexpr bool enable_stderr_diag = (HUAWEI_ENABLE_STDERR_DIAG != 0);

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

struct FastInput {
    inline int nextChar() {
        return getchar_unlocked();
    }

    inline bool skipSpaces(int& c) {
        do {
            c = nextChar();
            if (c == EOF) return false;
        } while (c <= ' ');
        return true;
    }

    bool readInt(int& out) {
        int c;
        if (!skipSpaces(c)) return false;
        int sign = 1;
        if (c == '-' || c == '+') {
            sign = (c == '-') ? -1 : 1;
            c = nextChar();
        }

        long long v = 0;
        while (c >= '0' && c <= '9') {
            v = v * 10 + (c - '0');
            c = nextChar();
        }
        out = (int)(sign * v);
        return true;
    }

    bool readDouble(ld& out) {
        int c;
        if (!skipSpaces(c)) return false;
        int sign = 1;
        if (c == '-' || c == '+') {
            sign = (c == '-') ? -1 : 1;
            c = nextChar();
        }

        unsigned long long intPart = 0;
        while (c >= '0' && c <= '9') {
            intPart = intPart * 10 + (c - '0');
            c = nextChar();
        }

        ld val = (ld)intPart;
        if (c == '.') {
            unsigned long long fracPart = 0;
            unsigned long long fracScale = 1;
            while (true) {
                c = nextChar();
                if (c < '0' || c > '9') break;
                if (fracScale <= (std::numeric_limits<unsigned long long>::max() / 10ULL)) {
                    fracPart = fracPart * 10ULL + (unsigned long long)(c - '0');
                    fracScale *= 10ULL;
                }
            }
            if (fracScale > 1) val += (ld)fracPart / (ld)fracScale;
        }

        if (c == 'e' || c == 'E') {
            int expSign = 1;
            int expVal = 0;
            c = nextChar();
            if (c == '-' || c == '+') {
                expSign = (c == '-') ? -1 : 1;
                c = nextChar();
            }
            while (c >= '0' && c <= '9') {
                expVal = expVal * 10 + (c - '0');
                c = nextChar();
            }
            val *= std::pow((ld)10, (ld)(expSign * expVal));
        }

        out = sign < 0 ? -val : val;
        return true;
    }

    bool readToken(string& out) {
        int c;
        if (!skipSpaces(c)) return false;
        out.clear();
        while (c > ' ') {
            out.push_back((char)c);
            c = nextChar();
        }
        return true;
    }
};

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

static ld polygonArea2(const vector<Pt>& p) {
    ld s = 0; int n = (int)p.size();
    if (n < 2) return 0;
    for (int i = 0; i + 1 < n; ++i) s += cross(p[i], p[i + 1]);
    s += cross(p[n - 1], p[0]);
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
        int i1 = i + 1 < n ? i + 1 : i + 1 - n;
        int i2 = i + 2 < n ? i + 2 : i + 2 - n;
        ld c = cross(p[i], p[i1], p[i2]);
        if (fast_abs(c) <= sep_eps) continue;
        if (s == 0) s = c;
        else if (c * s < 0) return false;
    }
    return true;
}

static int countReflexVertices(const vector<Pt>& poly) {
    int n = (int)poly.size();
    if (n < 3) return 0;
    int cnt = 0;
    for (int i = 0; i < n; ++i) {
        int prv = i > 0 ? i - 1 : n - 1;
        int nxt = i + 1 < n ? i + 1 : 0;
        if (cross(poly[prv], poly[i], poly[nxt]) < -sep_eps) ++cnt;
    }
    return cnt;
}

static inline ld polygonAreaAbs(const vector<Pt>& poly) {
    return fast_abs(polygonArea2(poly)) * 0.5;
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
            const Pt& prv = poly[i > 0 ? i - 1 : n - 1];
            const Pt& cur = poly[i];
            const Pt& nxt = poly[i + 1 < n ? i + 1 : 0];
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

struct HalfPlane { Pt n; ld rhs; };

struct PolyCell {
    vector<Pt> p;
    vector<HalfPlane> hp;
    int hp_start = 0;
    Box box;
    ld area = 0;
};

static void buildHalfPlanes(PolyCell& c) {
    int n = (int)c.p.size();
    c.hp.resize(n);
    for (int i = 0; i < n; ++i) {
        int nxt = i + 1 < n ? i + 1 : 0;
        Pt a = c.p[i], b = c.p[nxt], e = b - a;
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

static inline long long quantizeSignature(ld x) { return std::llround(x / signature_quant); }

static CellSignature buildCellSignature(const PolyCell& cell) {
    CellSignature sig;
    sig.n = (int)cell.p.size();
    sig.area = quantizeSignature(cell.area);
    sig.minx = quantizeSignature(cell.box.minx); sig.maxx = quantizeSignature(cell.box.maxx);
    sig.miny = quantizeSignature(cell.box.miny); sig.maxy = quantizeSignature(cell.box.maxy);

    std::uint64_t edgeHash = 1469598103934665603ull;
    size_t csz = cell.p.size();
    for (size_t i = 0; i < csz; ++i) {
        Pt e = cell.p[i + 1 < csz ? i + 1 : 0] - cell.p[i];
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
    if (cells.size() <= 1) return cells;

    vector<int> ord(cells.size());
    std::iota(ord.begin(), ord.end(), 0);
    std::sort(ord.begin(), ord.end(), [&](int i, int j) {
        if (fast_abs(cells[i].area - cells[j].area) > sep_eps) return cells[i].area > cells[j].area;
        return cells[i].p.size() > cells[j].p.size();
    });

    Box allBox;
    for (const auto& c : cells) {
        allBox.add({c.box.minx, c.box.miny});
        allBox.add({c.box.maxx, c.box.maxy});
    }
    int gridN = std::max(1, (int)std::sqrt((double)cells.size()) * 2);
    ld gw = std::max<ld>(1e-6, allBox.maxx - allBox.minx);
    ld gh = std::max<ld>(1e-6, allBox.maxy - allBox.miny);
    ld gdx = gw / gridN, gdy = gh / gridN;
    auto gclampX = [&](ld x) -> int { return std::max(0, std::min((int)((x - allBox.minx) / gdx), gridN - 1)); };
    auto gclampY = [&](ld y) -> int { return std::max(0, std::min((int)((y - allBox.miny) / gdy), gridN - 1)); };
    int totalBuckets = gridN * gridN;
    vector<vector<int>> grid(totalBuckets);

    vector<PolyCell> keep; keep.reserve(cells.size());
    vector<int> vstamp; vstamp.reserve(cells.size());
    int curStamp = 0;

    for (int id : ord) {
        ++curStamp;
        int x0 = gclampX(cells[id].box.minx), x1 = gclampX(cells[id].box.maxx);
        int y0 = gclampY(cells[id].box.miny), y1 = gclampY(cells[id].box.maxy);

        bool contained = false;
        for (int gy = y0; gy <= y1 && !contained; ++gy) {
            for (int gx = x0; gx <= x1 && !contained; ++gx) {
                for (int kidx : grid[gy * gridN + gx]) {
                    if (vstamp[kidx] == curStamp) continue;
                    vstamp[kidx] = curStamp;

                    const auto& big = keep[kidx];
                    if (big.area + sep_eps < cells[id].area) continue;
                    if (!boxContains(big.box, cells[id].box, bound_eps)) continue;
                    if (!cellContainedIn(cells[id], big)) continue;

                    ld areaTol = area_tol_scale * std::max<ld>(1.0, std::max(big.area, cells[id].area));
                    if (big.area - cells[id].area > areaTol || cellEquivalent(cells[id], big) ||
                        cellHasStrictVertexInside(cells[id], big)) {
                        contained = true; break;
                    }
                }
            }
        }

        if (!contained) {
            int kidx = (int)keep.size();
            keep.push_back(std::move(cells[id]));
            vstamp.push_back(0);

            int kx0 = gclampX(keep.back().box.minx), kx1 = gclampX(keep.back().box.maxx);
            int ky0 = gclampY(keep.back().box.miny), ky1 = gclampY(keep.back().box.maxy);
            for (int ky = ky0; ky <= ky1; ++ky)
                for (int kx = kx0; kx <= kx1; ++kx)
                    grid[ky * gridN + kx].push_back(kidx);
        }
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
        int targetBins = std::max(4, (int)std::sqrt((ld)cells.size()) * cell_grid_scale + cell_grid_bias);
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
    vector<HalfPlane> flatHP;

    struct BVHNode { Box box; int l = -1, r = -1, start = 0, cnt = 0; };
    vector<int> segOrd;
    vector<BVHNode> segTree;
    int segRoot = -1;

    void compactHalfPlanes() {
        size_t total = 0;
        for (const auto& c : cells) total += c.hp.size();
        flatHP.clear();
        flatHP.reserve(total);
        for (auto& c : cells) {
            c.hp_start = (int)flatHP.size();
            flatHP.insert(flatHP.end(), c.hp.begin(), c.hp.end());
            vector<HalfPlane>().swap(c.hp);
        }
    }

    inline int pointInConvexFlat(int ci, const Pt& q, ld eps = bound_eps) const {
        const PolyCell& poly = cells[ci];
        if (q.x < poly.box.minx - eps || q.x > poly.box.maxx + eps ||
            q.y < poly.box.miny - eps || q.y > poly.box.maxy + eps) return 0;
        bool on = false;
        const HalfPlane* hp = flatHP.data() + poly.hp_start;
        int n = (int)poly.p.size();
        for (int i = 0; i < n; ++i) {
            ld d = hp[i].n.x * q.x + hp[i].n.y * q.y - hp[i].rhs;
            if (d > eps) return 0;
            if (d >= -eps) on = true;
        }
        return on ? 1 : 2;
    }

    int pointInUnion(const Pt& q, ld eps = bound_eps) const {
        if (cells.empty() || !unionBox.contains(q, eps)) return 0;
        bool on = false;

        if (!flatHP.empty()) {
            if (cellGrid.ready) {
                int bid = cellGrid.id(cellGrid.clampX(q.x), cellGrid.clampY(q.y));
                for (int ptr = cellGrid.offset[bid]; ptr < cellGrid.offset[bid + 1]; ++ptr) {
                    int st = pointInConvexFlat(cellGrid.items[ptr], q, eps);
                    if (st == 2) return 2;
                    if (st == 1) on = true;
                }
                return on ? 1 : 0;
            }
            for (int i = 0; i < (int)cells.size(); ++i) {
                int st = pointInConvexFlat(i, q, eps);
                if (st == 2) return 2;
                if (st == 1) on = true;
            }
            return on ? 1 : 0;
        }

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

        if (!flatHP.empty()) {
            if (cellGrid.ready) {
                int bid = cellGrid.id(cellGrid.clampX(q.x), cellGrid.clampY(q.y));
                for (int ptr = cellGrid.offset[bid]; ptr < cellGrid.offset[bid + 1]; ++ptr) {
                    int id = cellGrid.items[ptr];
                    if (id == skipCell) continue;
                    int st = pointInConvexFlat(id, q, eps);
                    if (st == 2) return 2;
                    if (st == 1) on = true;
                }
                return on ? 1 : 0;
            }
            for (int id = 0; id < (int)cells.size(); ++id) {
                if (id == skipCell) continue;
                int st = pointInConvexFlat(id, q, eps);
                if (st == 2) return 2;
                if (st == 1) on = true;
            }
            return on ? 1 : 0;
        }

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
        int edgeBins = std::max(4, (int)std::sqrt((ld)E) * edge_grid_scale + edge_grid_bias);
        BucketGrid edgeGrid;
        edgeGrid.init(edgeBox, edgeBins * edgeBins);

        size_t totalRefs = 0;
        for (int i = 0; i < E; ++i) totalRefs += (size_t)edgeGrid.addBox(edges[i].box, i);

        size_t gridRefLimit = std::max<size_t>((size_t)edge_grid_ref_min, (size_t)E * (size_t)edge_grid_ref_factor);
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

        if (r - l <= bvh_leaf_size) {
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
        static constexpr array<int, 9> interiorSeedOrder = {4, 1, 3, 5, 7, 0, 2, 6, 8};

        for (int y = 0; y < cellGrid.ny; ++y) {
            for (int x = 0; x < cellGrid.nx; ++x) {
                int bid = cellGrid.id(x, y);
                if (!bucketState.empty() && bucketState[bid] == 0) continue;

                ld x0 = cellGrid.minx + x * cellGrid.dx, y0 = cellGrid.miny + y * cellGrid.dy;
                array<int, 9> seeds; seeds.fill(-1); int count = 0;
                int wanted = 9;
                if (!bucketState.empty() && bucketState[bid] == 2) {
                    wanted = std::max(1, std::min(interior_seed_count, 9));
                }
                for (int ordIdx = 0; ordIdx < wanted; ++ordIdx) {
                    int k = (wanted == 9 ? ordIdx : interiorSeedOrder[ordIdx]);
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

    void build(const vector<Pt>& A, const vector<Pt>& B) {
        auto trisA = triangulateEarClipping(A);
        auto trisB = triangulateEarClipping(B);

        vector<PolyCell> raw;
        raw.reserve(trisA.size() * trisB.size());
        for (const auto& ta : trisA) {
            for (const auto& tb : trisB) {
                PolyCell cell = triMinkowskiCell(ta, tb);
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
        compactHalfPlanes();

        boundary = buildBoundarySegments();
        buildBucketStates();
        buildSegBVHIndex();
        buildBucketSeeds();
        if (enable_stderr_diag) {
            cerr << "[diag] general cells=" << cells.size()
                 << " boundary=" << boundary.size()
                 << " grid=" << cellGrid.nx << "x" << cellGrid.ny
                 << " interiorSeedCount=" << interior_seed_count << '\n';
        }
    }

    Pt solve(const Pt& q) const {
        if (queryUnionState(q) != 2) return {0, 0};
        Pt ans = inflateVector(nearestBoundaryVector(q), 3.5e-6);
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

        if (r - l <= bvh_leaf_size) {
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
        size_t idx = ((kx * 0x9e3779b97f4a7c15ull) ^ (ky * 0x517cc1b727220a95ull)) & mask;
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
        size_t idx = ((kx * 0x9e3779b97f4a7c15ull) ^ (ky * 0x517cc1b727220a95ull)) & mask;
        while (table[idx].full) {
            if (table[idx].kx == kx && table[idx].ky == ky) return;
            idx = (idx + 1) & mask;
        }
        table[idx] = {kx, ky, ans, true};
    }
};

struct Solver {
    struct ApproxPlan {
        bool useHull = false;
        vector<Pt> hullA;
        vector<Pt> hullB;
    };

    bool convexMode = false;
    bool hullMode = false;
    ConvexSolver satConvex;
    ConvexRegionSolver hull;
    GeneralSolver general;
    mutable FastCache queryCache;

    static ApproxPlan chooseApproxPlan(const vector<Pt>& A, const vector<Pt>& B) {
        ApproxPlan plan;
        long long nA = (long long)A.size();
        long long nB = (long long)B.size();
        long long triA = std::max<long long>(1, nA - 2);
        long long triB = std::max<long long>(1, nB - 2);
        long long triProduct = triA * triB;
        long long vertexProduct = nA * nB;

        if (triProduct <= route_small_tri_cap && vertexProduct <= route_small_vertex_cap) {
            if (enable_stderr_diag) {
                cerr << "[diag] route=exact-small triProduct=" << triProduct
                     << " vertexProduct=" << vertexProduct << '\n';
            }
            return plan;
        }

        int reflexA = countReflexVertices(A);
        int reflexB = countReflexVertices(B);
        long long reflexProduct = (long long)std::max(1, reflexA) * (long long)std::max(1, reflexB);

        // Hard cap: beyond this range, keep the conservative hull fallback.
        if (triProduct > route_hard_tri_cap || vertexProduct > route_hard_vertex_cap || reflexProduct > route_hard_reflex_cap) {
            plan.useHull = true;
            plan.hullA = convexHull(A);
            plan.hullB = convexHull(B);
            if (enable_stderr_diag) {
                cerr << "[diag] route=hull-hard triProduct=" << triProduct
                     << " vertexProduct=" << vertexProduct
                     << " reflexProduct=" << reflexProduct << '\n';
            }
            return plan;
        }

        plan.hullA = convexHull(A);
        plan.hullB = convexHull(B);

        long long hullProduct = (long long)plan.hullA.size() * (long long)plan.hullB.size();
        ld areaA = polygonAreaAbs(A);
        ld areaB = polygonAreaAbs(B);
        ld areaHullA = polygonAreaAbs(plan.hullA);
        ld areaHullB = polygonAreaAbs(plan.hullB);
        ld fillA = areaHullA <= sep_eps ? 1.0 : areaA / areaHullA;
        ld fillB = areaHullB <= sep_eps ? 1.0 : areaB / areaHullB;
        ld fillMin = std::min(fillA, fillB);
        ld fillProduct = fillA * fillB;

        // Escape hatch: allow the exact path a bit above the old size threshold
        // only when the hull approximation is likely to be loose but workload is
        // still moderate.
        bool exactEscape =
            triProduct <= route_escape_tri_cap &&
            vertexProduct <= route_escape_vertex_cap &&
            reflexProduct <= route_escape_reflex_cap &&
            hullProduct <= route_escape_hull_cap &&
            (fillMin <= route_escape_fill_min || fillProduct <= route_escape_fill_product);

        plan.useHull = !exactEscape;
        if (enable_stderr_diag) {
            cerr << "[diag] route=" << (plan.useHull ? "hull-mid" : "exact-mid")
                 << " triProduct=" << triProduct
                 << " vertexProduct=" << vertexProduct
                 << " reflexProduct=" << reflexProduct
                 << " hullProduct=" << hullProduct
                 << " fillMin=" << fillMin
                 << " fillProduct=" << fillProduct << '\n';
        }
        if (!plan.useHull) {
            plan.hullA.clear();
            plan.hullB.clear();
        }
        return plan;
    }

    void build(vector<Pt> A, vector<Pt> B) {
        A = cleanPolygon(A); B = cleanPolygon(B);
        if (polygonArea2(A) < 0) std::reverse(A.begin(), A.end());
        if (polygonArea2(B) < 0) std::reverse(B.begin(), B.end());

        convexMode = isConvexCCW(A) && isConvexCCW(B);
        hullMode = false;

        if (convexMode) {
            if (enable_stderr_diag) cerr << "[diag] route=convex-sat\n";
            satConvex.configure(0, 3.5e-6);
            satConvex.build(A, B);
            return;
        }

        ApproxPlan approxPlan = chooseApproxPlan(A, B);
        if (approxPlan.useHull) {
            hullMode = true;
            if (enable_stderr_diag) cerr << "[diag] build=hull\n";
            hull.build(std::move(approxPlan.hullA), std::move(approxPlan.hullB), 3.5e-6);
            return;
        }

        if (enable_stderr_diag) cerr << "[diag] build=general\n";
        general.build(A, B);
    }

    void initCache(int queriesCount) {
        queryCache.init(queriesCount);
    }

    Pt solve(const Pt& q) const {
        // SAT convex solve (~26ns) is faster than cache overhead (~40ns), skip cache
        if (convexMode) return satConvex.solve(q);

        Pt cachedAns;
        if (queryCache.lookup(q.x, q.y, cachedAns)) return cachedAns;

        Pt result;
        if (hullMode) result = hull.solve(q);
        else result = general.solve(q);
        queryCache.insert(q.x, q.y, result);
        return result;
    }
};

int main() {
    FastInput in;
    int n1 = 0, n2 = 0;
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
        std::fputs("OK\n", stdout);
        std::fflush(stdout);
        if (!in.readInt(m)) return 0;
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
        if (!in.readDouble(q.x) || !in.readDouble(q.y)) return 0;
        Pt ans = solver.solve(q);

        if (ans.x == 0.0 && ans.y == 0.0) {
            out.append("0.00000 0.00000\n", 16);
        } else {
            appendFixed5(out, ans.x);
            out.push_back(' ');
            appendFixed5(out, ans.y);
            out.push_back('\n');
        }
    }

    if (interactive) {
        string ok2;
        if (!in.readToken(ok2) || ok2 != "OK") return 0;
    }
    out += "OK\n";

    std::fwrite(out.data(), 1, out.size(), stdout);
    if (interactive) std::fflush(stdout);
    return 0;
}
