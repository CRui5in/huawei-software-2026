#pragma GCC optimize("O3,unroll-loops")

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <sstream>
#include <string>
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

static constexpr ld EPS = 1e-12;
static constexpr ld POINT_EPS = 1e-10;
static constexpr ld STRICT_EPS = 5e-11;

static inline ld fast_abs(ld x) { return x < 0 ? -x : x; }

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

static inline bool samePt(const Pt& a, const Pt& b, ld e = 1e-12) {
    return fast_abs(a.x - b.x) <= e && fast_abs(a.y - b.y) <= e;
}

static inline bool lexPt(const Pt& a, const Pt& b) {
    if (fast_abs(a.x - b.x) > EPS) return a.x < b.x;
    return a.y < b.y - EPS;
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
        if (fast_abs(c) <= EPS) continue;
        if (s == 0) s = c;
        else if (c * s < 0) return false;
    }
    return true;
}

static vector<Pt> convexHull(vector<Pt> pts) {
    std::sort(pts.begin(), pts.end(), lexPt);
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
        while (lower.size() >= 2 && cross(lower[lower.size() - 2], lower.back(), p) <= EPS) lower.pop_back();
        lower.push_back(p);
    }
    for (int i = (int)pts.size() - 1; i >= 0; --i) {
        const auto& p = pts[i];
        while (upper.size() >= 2 && cross(upper[upper.size() - 2], upper.back(), p) <= EPS) upper.pop_back();
        upper.push_back(p);
    }
    lower.pop_back();
    upper.pop_back();
    lower.insert(lower.end(), upper.begin(), upper.end());
    if (lower.size() >= 3 && polygonArea2(lower) < 0) std::reverse(lower.begin(), lower.end());
    return lower;
}

static bool pointInTriangleInclusive(const Pt& p, const Pt& a, const Pt& b, const Pt& c) {
    ld c1 = cross(a, b, p), c2 = cross(b, c, p), c3 = cross(c, a, p);
    bool nonneg = (c1 >= -EPS && c2 >= -EPS && c3 >= -EPS);
    bool nonpos = (c1 <= EPS && c2 <= EPS && c3 <= EPS);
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
        if (cross(poly[(i - 1 + n) % n], poly[i], poly[(i + 1) % n]) <= EPS) {
            allConvex = false;
            break;
        }
    }
    if (allConvex) {
        tris.reserve(n - 2);
        for (int i = 1; i + 1 < n; ++i) tris.push_back({poly[0], poly[i], poly[i + 1]});
        return tris;
    }

    vector<int> idx(n);
    std::iota(idx.begin(), idx.end(), 0);
    int guard = 0;
    tris.reserve(n);

    while ((int)idx.size() > 3 && guard < n * n * 6) {
        bool cut = false;
        int m = (int)idx.size();
        for (int ii = 0; ii < m; ++ii) {
            int ip = idx[(ii - 1 + m) % m];
            int ic = idx[ii];
            int in = idx[(ii + 1) % m];
            const Pt &a = poly[ip], &b = poly[ic], &c = poly[in];
            if (cross(a, b, c) <= EPS) continue;

            bool hasPoint = false;
            for (int jj = 0; jj < m; ++jj) {
                int k = idx[jj];
                if (k == ip || k == ic || k == in) continue;
                if (pointInTriangleInclusive(poly[k], a, b, c)) {
                    hasPoint = true;
                    break;
                }
            }
            if (hasPoint) continue;

            tris.push_back({a, b, c});
            idx.erase(idx.begin() + ii);
            cut = true;
            break;
        }
        if (!cut) break;
        ++guard;
    }

    if ((int)idx.size() == 3) {
        tris.push_back({poly[idx[0]], poly[idx[1]], poly[idx[2]]});
    } else {
        vector<Pt> rest;
        rest.reserve(idx.size());
        for (int id : idx) rest.push_back(poly[id]);
        if (polygonArea2(rest) < 0) std::reverse(rest.begin(), rest.end());
        for (int i = 1; i + 1 < (int)rest.size(); ++i) {
            if (fast_abs(cross(rest[0], rest[i], rest[i + 1])) > EPS) {
                tris.push_back({rest[0], rest[i], rest[i + 1]});
            }
        }
    }
    return tris;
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
        Pt out = (len <= EPS ? Pt{0, 0} : Pt{e.y / len, -e.x / len}); // CCW outward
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
        if (fast_abs(a2) > EPS) {
            if (a2 < 0) std::reverse(hull.begin(), hull.end());
            res.box = boxOf(hull);
            res.area = fast_abs(a2) * 0.5;
            res.p = std::move(hull);
            buildHalfPlanes(res);
        }
    }
    return res;
}

static int pointInConvexRobust(const PolyCell& poly, const Pt& q, ld eps = POINT_EPS) {
    if (!poly.box.contains(q, eps)) return 0;
    bool on = false;
    for (const auto& h : poly.hp) {
        ld d = dot(h.n, q) - h.rhs; // inside => d <= 0
        if (d > eps) return 0;
        if (fast_abs(d) <= eps) on = true;
    }
    return on ? 1 : 2;
}

static bool isStrictlyInside(const Pt& p, const PolyCell& cell) {
    if (!cell.box.contains(p, STRICT_EPS)) return false;
    for (const auto& h : cell.hp) {
        if (dot(h.n, p) - h.rhs >= -STRICT_EPS) return false;
    }
    return true;
}

static bool cellContainedIn(const PolyCell& small, const PolyCell& large) {
    if (!boxOverlap(small.box, large.box, POINT_EPS)) return false;
    for (const auto& v : small.p) {
        if (pointInConvexRobust(large, v, POINT_EPS) == 0) return false;
    }
    return true;
}

static vector<PolyCell> pruneContainedCells(vector<PolyCell> cells) {
    vector<int> ord(cells.size());
    std::iota(ord.begin(), ord.end(), 0);
    std::sort(ord.begin(), ord.end(), [&](int i, int j) {
        if (fast_abs(cells[i].area - cells[j].area) > EPS) return cells[i].area > cells[j].area;
        return cells[i].p.size() > cells[j].p.size();
    });

    vector<PolyCell> keep;
    keep.reserve(cells.size());
    for (int id : ord) {
        bool contained = false;
        for (const auto& big : keep) {
            if (big.area + EPS < cells[id].area) continue;
            if (big.box.minx - EPS <= cells[id].box.minx && big.box.maxx + EPS >= cells[id].box.maxx &&
                big.box.miny - EPS <= cells[id].box.miny && big.box.maxy + EPS >= cells[id].box.maxy) {
                if (cellContainedIn(cells[id], big)) {
                    contained = true;
                    break;
                }
            }
        }
        if (!contained) keep.push_back(std::move(cells[id]));
    }
    return keep;
}

struct Segment {
    Pt a, b;
    Box box;
};

struct EdgeInfo {
    Pt a, b;
    Pt outward;
    int cellId;
    Box box;
};

static inline void addUniqueParam(vector<ld>& ts, ld t) {
    if (t < -EPS || t > 1 + EPS) return;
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

    if (fast_abs(rxs) <= EPS && fast_abs(qpxr) <= EPS) {
        ld rr = norm2(r), ss = norm2(s);
        if (rr <= EPS || ss <= EPS) return;

        ld t0 = dot(q - p, r) / rr, t1 = dot(q2 - p, r) / rr;
        if (t0 > t1) std::swap(t0, t1);
        ld lt = std::max<ld>(0, t0), rt = std::min<ld>(1, t1);
        if (lt <= rt + EPS) {
            addUniqueParam(tp, lt);
            addUniqueParam(tp, rt);
        }

        ld u0 = dot(p - q, s) / ss, u1 = dot(p2 - q, s) / ss;
        if (u0 > u1) std::swap(u0, u1);
        ld lu = std::max<ld>(0, u0), ru = std::min<ld>(1, u1);
        if (lu <= ru + EPS) {
            addUniqueParam(tq, lu);
            addUniqueParam(tq, ru);
        }
        return;
    }

    if (fast_abs(rxs) <= EPS) return;

    ld t = cross(qp, s) / rxs;
    ld u = cross(qp, r) / rxs;
    if (t >= -EPS && t <= 1 + EPS && u >= -EPS && u <= 1 + EPS) {
        addUniqueParam(tp, t);
        addUniqueParam(tq, u);
    }
}

struct UniformGrid {
    int nx = 0, ny = 0;
    ld minx = 0, miny = 0, dx = 1, dy = 1;
    vector<int> head, next_node, val;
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
        int x0 = clampX(b.minx), x1 = clampX(b.maxx);
        int y0 = clampY(b.miny), y1 = clampY(b.maxy);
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

struct ConvexSolver {
    struct AxisData {
        Pt axis;
        ld amin, amax, bmin0, bmax0;
    };

    vector<AxisData> axes;
    Box boxA, boxB0;

    static Pt normalize(const Pt& v) {
        ld len = std::sqrt(std::max<ld>(0, norm2(v)));
        if (len <= EPS) return {0, 0};
        return v / len;
    }

    static std::pair<ld, ld> project(const vector<Pt>& poly, const Pt& axis) {
        ld mn = dot(poly[0], axis), mx = mn;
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
                if (norm2(ax) <= EPS) continue;
                bool dup = false;
                for (const auto& ex : candAxes) {
                    if (fast_abs(cross(ex, ax)) <= 1e-10 && fast_abs(dot(ex, ax)) > 0.999999999) {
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
            auto pa = project(A, ax), pb = project(B, ax);
            axes.push_back({ax, pa.first, pa.second, pb.first, pb.second});
        }
    }

    Pt solve(const Pt& shift) const {
        if (boxA.maxx <= boxB0.minx + shift.x || boxB0.maxx + shift.x <= boxA.minx ||
            boxA.maxy <= boxB0.miny + shift.y || boxB0.maxy + shift.y <= boxA.miny) {
            return {0, 0};
        }

        ld bestOverlap = std::numeric_limits<ld>::infinity();
        Pt bestVector{0, 0};

        for (const auto& ad : axes) {
            ld ofs = dot(shift, ad.axis);
            ld bmin = ad.bmin0 + ofs;
            ld bmax = ad.bmax0 + ofs;

            ld overlap_right = ad.amax - bmin;
            ld overlap_left = bmax - ad.amin;

            if (overlap_right <= POINT_EPS || overlap_left <= POINT_EPS) return {0, 0};

            if (overlap_right < overlap_left) {
                if (overlap_right < bestOverlap) {
                    bestOverlap = overlap_right;
                    bestVector = ad.axis * overlap_right;
                }
            } else {
                if (overlap_left < bestOverlap) {
                    bestOverlap = overlap_left;
                    bestVector = ad.axis * (-overlap_left);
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
        int l = -1, r = -1;
        int start = 0, cnt = 0; // leaf if cnt > 0
    };

    vector<int> segOrd;
    vector<BVHNode> segTree;
    int segRoot = -1;

    int pointInUnion(const Pt& q, ld eps = POINT_EPS) const {
        if (!unionBox.contains(q, eps)) return 0;
        bool on = false;

        ++curStampCell;
        if (curStampCell == std::numeric_limits<int>::max()) {
            std::fill(stampCell.begin(), stampCell.end(), 0);
            curStampCell = 1;
        }

        if (cellGrid.ready) {
            int ix = cellGrid.clampX(q.x), iy = cellGrid.clampY(q.y);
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

    int pointInUnionExcept(const Pt& q, int skipCell, ld eps = POINT_EPS) const {
        if (!unionBox.contains(q, eps)) return 0;
        bool on = false;

        ++curStampCell;
        if (curStampCell == std::numeric_limits<int>::max()) {
            std::fill(stampCell.begin(), stampCell.end(), 0);
            curStampCell = 1;
        }

        if (cellGrid.ready) {
            int ix = cellGrid.clampX(q.x), iy = cellGrid.clampY(q.y);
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
        if (len2 <= EPS) return a;
        ld t = dot(p - a, ab) / len2;
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        return a + ab * t;
    }

    static ld rectMinDist2(const Pt& q, const Box& b) {
        ld dx = 0, dy = 0;
        if (q.x < b.minx) dx = b.minx - q.x;
        else if (q.x > b.maxx) dx = q.x - b.maxx;
        if (q.y < b.miny) dy = b.miny - q.y;
        else if (q.y > b.maxy) dy = q.y - b.maxy;
        return dx * dx + dy * dy;
    }

    vector<Segment> buildBoundarySegments() const {
        vector<EdgeInfo> edges;
        edges.reserve(cells.size() * 5);

        for (int cid = 0; cid < (int)cells.size(); ++cid) {
            int n = (int)cells[cid].p.size();
            for (int i = 0; i < n; ++i) {
                Pt a = cells[cid].p[i], b = cells[cid].p[(i + 1) % n];
                Pt e = b - a;
                ld len = std::sqrt(std::max<ld>(0, norm2(e)));
                if (len <= EPS) continue;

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
        vector<vector<ld>> params(E);
        for (int i = 0; i < E; ++i) {
            params[i].push_back(0);
            params[i].push_back(1);
        }

        vector<int> ord(E);
        std::iota(ord.begin(), ord.end(), 0);
        std::sort(ord.begin(), ord.end(), [&](int i, int j) {
            if (fast_abs(edges[i].box.minx - edges[j].box.minx) > EPS) return edges[i].box.minx < edges[j].box.minx;
            return edges[i].box.miny < edges[j].box.miny;
        });

        for (int ii = 0; ii < E; ++ii) {
            int i = ord[ii];
            for (int jj = ii + 1; jj < E; ++jj) {
                int j = ord[jj];
                if (edges[j].box.minx > edges[i].box.maxx + EPS) break;
                if (edges[i].cellId == edges[j].cellId) continue;
                if (!boxOverlap(edges[i].box, edges[j].box, EPS)) continue;
                segmentIntersectionParams(edges[i].a, edges[i].b, params[i], edges[j].a, edges[j].b, params[j]);
            }
        }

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
                if (us.empty() || fast_abs(t - us.back()) > 1e-14) us.push_back(t);
            }

            Pt dir = edges[i].b - edges[i].a;
            for (int k = 0; k + 1 < (int)us.size(); ++k) {
                ld l = us[k], r = us[k + 1];
                if (r - l <= 1e-14) continue;

                Pt s = edges[i].a + dir * l;
                Pt t = edges[i].a + dir * r;
                Pt mid = (s + t) * 0.5;

                // 用 outward 方向探针判断是否为 union 真外边界
                Pt probe = mid + edges[i].outward * delta;
                bool covered = pointInUnionExcept(probe, edges[i].cellId, 1e-9) != 0;

                if (!covered) {
                    Segment seg;
                    seg.a = s;
                    seg.b = t;
                    seg.box.add(s);
                    seg.box.add(t);
                    out.push_back(seg);
                }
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

        std::nth_element(segOrd.begin() + l, segOrd.begin() + m, segOrd.begin() + r,
            [&](int i, int j) {
                ld ci = splitX ? (boundary[i].a.x + boundary[i].b.x)
                               : (boundary[i].a.y + boundary[i].b.y);
                ld cj = splitX ? (boundary[j].a.x + boundary[j].b.x)
                               : (boundary[j].a.y + boundary[j].b.y);
                if (fast_abs(ci - cj) > EPS) return ci < cj;
                ld di = splitX ? (boundary[i].a.y + boundary[i].b.y)
                               : (boundary[i].a.x + boundary[i].b.x);
                ld dj = splitX ? (boundary[j].a.y + boundary[j].b.y)
                               : (boundary[j].a.x + boundary[j].b.x);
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
        auto trisA = triangulateEarClipping(A);
        auto trisB = triangulateEarClipping(B);

        vector<PolyCell> raw;
        raw.reserve(trisA.size() * trisB.size());
        for (const auto& ta : trisA) {
            for (const auto& tb : trisB) {
                PolyCell cell = triMinkowskiCell(ta, tb);
                if (cell.p.size() >= 3 && cell.area > EPS) raw.push_back(std::move(cell));
            }
        }

        cells = pruneContainedCells(std::move(raw));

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

        boundary = buildBoundarySegments();
        buildSegBVHIndex();
    }

    Pt solve(const Pt& q) const {
        if (pointInUnion(q) != 2) return {0, 0};
        Pt ans = nearestBoundaryVector(q);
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
        A = cleanPolygon(A);
        B = cleanPolygon(B);

        if (polygonArea2(A) < 0) std::reverse(A.begin(), A.end());
        if (polygonArea2(B) < 0) std::reverse(B.begin(), B.end());

        convexMode = isConvexCCW(A) && isConvexCCW(B);
        if (convexMode) convex.build(A, B);
        else general.build(A, B);
    }

    Pt solve(const Pt& q) const {
        return convexMode ? convex.solve(q) : general.solve(q);
    }
};

int main() {
    std::ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n1, n2;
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

    for (int i = 0; i < m; ++i) {
        Pt ans = solver.solve(queries[i]);
        out << ans.x << ' ' << ans.y << '\n';
    }
    out << "OK\n";

    cout << out.str();
    if (interactive) cout.flush();
    return 0;
}