#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using std::string;
using std::vector;

struct Pt {
    double x = 0;
    double y = 0;
};

struct QueryRecipe {
    int insideCount = 0;
    int boundaryCount = 0;
    int outsideCount = 0;
    int axisCount = 0;
    bool repeatedBoundary = false;
    int repeatedPool = 0;
    double insideScale = 0.35;
    double boundaryJitter = 0.03;
    double outsideLo = 1.35;
    double outsideHi = 2.20;
};

static constexpr double PI = 3.1415926535897932384626433832795;

static double area2(const vector<Pt>& poly) {
    double s = 0;
    for (size_t i = 0; i < poly.size(); ++i) {
        const Pt& a = poly[i];
        const Pt& b = poly[(i + 1) % poly.size()];
        s += a.x * b.y - a.y * b.x;
    }
    return s;
}

static void ensureCCW(vector<Pt>& poly) {
    if (area2(poly) < 0) std::reverse(poly.begin(), poly.end());
}

static vector<Pt> regularPolygon(int n, double r, double rot = 0.0) {
    vector<Pt> poly;
    poly.reserve(n);
    for (int i = 0; i < n; ++i) {
        double ang = rot + 2.0 * PI * (double)i / (double)n;
        poly.push_back({r * std::cos(ang), r * std::sin(ang)});
    }
    ensureCCW(poly);
    return poly;
}

static vector<Pt> gearPolygon(int teeth, double outerR, double innerR, double rot = 0.0) {
    vector<Pt> poly;
    poly.reserve(teeth * 2);
    for (int i = 0; i < teeth * 2; ++i) {
        double ang = rot + PI * (double)i / (double)teeth;
        double r = (i & 1) ? innerR : outerR;
        poly.push_back({r * std::cos(ang), r * std::sin(ang)});
    }
    ensureCCW(poly);
    return poly;
}

static vector<Pt> wavyPolygon(int n, double baseR, double amp1, int freq1,
                              double amp2 = 0.0, int freq2 = 0, double rot = 0.0) {
    vector<Pt> poly;
    poly.reserve(n);
    for (int i = 0; i < n; ++i) {
        double ang = rot + 2.0 * PI * (double)i / (double)n;
        double r = baseR * (1.0 + amp1 * std::cos((double)freq1 * ang) +
                            amp2 * std::sin((double)freq2 * ang + 0.17));
        poly.push_back({r * std::cos(ang), r * std::sin(ang)});
    }
    ensureCCW(poly);
    return poly;
}

static vector<Pt> affineScale(vector<Pt> poly, double sx, double sy) {
    for (auto& p : poly) {
        p.x *= sx;
        p.y *= sy;
    }
    ensureCCW(poly);
    return poly;
}

static vector<Pt> rotatePoly(vector<Pt> poly, double ang) {
    double c = std::cos(ang), s = std::sin(ang);
    for (auto& p : poly) {
        double x = p.x, y = p.y;
        p.x = c * x - s * y;
        p.y = s * x + c * y;
    }
    ensureCCW(poly);
    return poly;
}

static double maxRadius(const vector<Pt>& poly) {
    double best = 0;
    for (const auto& p : poly) best = std::max(best, std::hypot(p.x, p.y));
    return best;
}

static Pt polar(double r, double ang) {
    return {r * std::cos(ang), r * std::sin(ang)};
}

static vector<Pt> buildQueries(const vector<Pt>& A, const vector<Pt>& B,
                               const QueryRecipe& recipe, int m, std::uint64_t seed) {
    std::mt19937_64 rng(seed);
    auto urand = [&](double lo, double hi) {
        std::uniform_real_distribution<double> dist(lo, hi);
        return dist(rng);
    };
    auto irand = [&](int lo, int hi) {
        std::uniform_int_distribution<int> dist(lo, hi);
        return dist(rng);
    };

    double reach = maxRadius(A) + maxRadius(B);
    vector<Pt> queries;
    queries.reserve(m);

    int insideCount = recipe.insideCount;
    int boundaryCount = recipe.boundaryCount;
    int outsideCount = recipe.outsideCount;
    int axisCount = recipe.axisCount;
    int assigned = insideCount + boundaryCount + outsideCount + axisCount;
    if (assigned < m) insideCount += (m - assigned);

    for (int i = 0; i < insideCount; ++i) {
        double ang = urand(-PI, PI);
        double r = reach * recipe.insideScale * std::sqrt(urand(0.0, 1.0));
        queries.push_back(polar(r, ang));
    }

    vector<Pt> repeatedPool;
    if (recipe.repeatedBoundary && recipe.repeatedPool > 0) {
        repeatedPool.reserve(recipe.repeatedPool);
        for (int i = 0; i < recipe.repeatedPool; ++i) {
            double ang = urand(-PI, PI);
            double jitter = urand(-recipe.boundaryJitter, recipe.boundaryJitter);
            repeatedPool.push_back(polar(reach * (1.0 + jitter), ang));
        }
    }

    for (int i = 0; i < boundaryCount; ++i) {
        if (!repeatedPool.empty()) {
            queries.push_back(repeatedPool[irand(0, (int)repeatedPool.size() - 1)]);
            continue;
        }
        double ang = urand(-PI, PI);
        double jitter = urand(-recipe.boundaryJitter, recipe.boundaryJitter);
        queries.push_back(polar(reach * (1.0 + jitter), ang));
    }

    for (int i = 0; i < outsideCount; ++i) {
        double ang = urand(-PI, PI);
        double r = reach * urand(recipe.outsideLo, recipe.outsideHi);
        queries.push_back(polar(r, ang));
    }

    static const double axisAngles[8] = {
        0.0, PI * 0.5, PI, -PI * 0.5,
        PI * 0.25, PI * 0.75, -PI * 0.25, -PI * 0.75
    };
    for (int i = 0; i < axisCount; ++i) {
        double ang = axisAngles[i % 8];
        double jitter = urand(-recipe.boundaryJitter * 0.5, recipe.boundaryJitter * 0.5);
        queries.push_back(polar(reach * (1.0 + jitter), ang));
    }

    if ((int)queries.size() > m) queries.resize(m);
    while ((int)queries.size() < m) {
        double ang = urand(-PI, PI);
        double r = reach * recipe.insideScale * std::sqrt(urand(0.0, 1.0));
        queries.push_back(polar(r, ang));
    }
    return queries;
}

static void writeCase(const std::filesystem::path& outPath,
                      const vector<Pt>& A, const vector<Pt>& B, const vector<Pt>& queries) {
    std::ofstream out(outPath);
    out << std::fixed << std::setprecision(5);
    out << A.size() << ' ' << B.size() << '\n';
    for (size_t i = 0; i < A.size(); ++i) {
        if (i) out << ' ';
        out << A[i].x << ' ' << A[i].y;
    }
    out << '\n';
    for (size_t i = 0; i < B.size(); ++i) {
        if (i) out << ' ';
        out << B[i].x << ' ' << B[i].y;
    }
    out << '\n';
    out << queries.size() << '\n';
    for (const auto& q : queries) out << q.x << ' ' << q.y << '\n';
}

struct SuiteCase {
    string fileName;
    string coverage;
    string intent;
    vector<Pt> A;
    vector<Pt> B;
    QueryRecipe recipe;
    int queries = 10000;
    std::uint64_t seed = 1;
};

int main() {
    namespace fs = std::filesystem;
    fs::path outDir = fs::path("generated");
    fs::create_directories(outDir);

    vector<SuiteCase> cases;

    cases.push_back({
        "convex_dense_10000.in",
        "convex route, dense hull, non-repeated queries",
        "Stress convex-convex BVH and 2e-5 safety margin on dense smooth polygons",
        regularPolygon(64, 1.00, 0.11),
        rotatePoly(regularPolygon(48, 0.82, 0.07), 0.19),
        {4200, 3200, 2200, 400, false, 0, 0.33, 0.018, 1.30, 2.10},
        10000,
        1001
    });

    cases.push_back({
        "convex_near_touch_10000.in",
        "convex route, numeric boundary stress",
        "Concentrate many queries near support radius to stress rounding and safety margin",
        affineScale(regularPolygon(22, 1.00, 0.03), 1.20, 0.85),
        rotatePoly(affineScale(regularPolygon(18, 0.92, 0.09), 0.78, 1.18), 0.31),
        {1200, 7200, 1200, 400, false, 0, 0.24, 0.0025, 1.18, 1.55},
        10000,
        1002
    });

    cases.push_back({
        "oneconv_spiky_direct_10000.in",
        "general exact direct, one convex side",
        "Keep triProduct under the direct exact gate while making the concave side visibly loose vs its hull",
        regularPolygon(72, 1.00, 0.02),
        rotatePoly(gearPolygon(40, 0.92, 0.52, 0.01), 0.14),
        {3600, 3600, 2200, 600, false, 0, 0.34, 0.030, 1.35, 2.15},
        10000,
        2001
    });

    cases.push_back({
        "oneconv_escape_10000.in",
        "general exact escape, one convex side, above direct gate",
        "Target triProduct just above 9000 but still within exactEscape using a very loose concave hull",
        regularPolygon(80, 1.00, 0.05),
        rotatePoly(gearPolygon(60, 0.90, 0.33, 0.02), 0.21),
        {3400, 3800, 2200, 600, false, 0, 0.32, 0.025, 1.35, 2.20},
        10000,
        2002
    });

    cases.push_back({
        "bothconcave_direct_10000.in",
        "general exact direct, both concave",
        "Keep both polygons concave but under the old direct gate to exercise exact union boundary build",
        rotatePoly(gearPolygon(34, 1.00, 0.58, 0.02), 0.07),
        rotatePoly(gearPolygon(30, 0.88, 0.49, 0.04), 0.33),
        {3600, 3600, 2200, 600, false, 0, 0.31, 0.030, 1.35, 2.20},
        10000,
        3001
    });

    cases.push_back({
        "bothconcave_hull_loose_10000.in",
        "hull fallback, deep concavity",
        "Force the hard cap and make the hull approximation deliberately loose",
        rotatePoly(gearPolygon(96, 1.00, 0.28, 0.01), 0.09),
        rotatePoly(gearPolygon(84, 0.92, 0.26, 0.03), 0.24),
        {3400, 3600, 2400, 600, false, 0, 0.30, 0.030, 1.35, 2.20},
        10000,
        3002
    });

    cases.push_back({
        "bothconcave_hull_tight_10000.in",
        "hull fallback, shallow concavity",
        "Force the hard cap with large but near-convex wavy polygons to compare against the loose-hull case",
        rotatePoly(wavyPolygon(180, 1.00, 0.09, 6, 0.03, 11, 0.01), 0.18),
        rotatePoly(wavyPolygon(170, 0.86, 0.07, 5, 0.02, 9, 0.03), 0.29),
        {3600, 3400, 2400, 600, false, 0, 0.31, 0.018, 1.30, 2.00},
        10000,
        3003
    });

    cases.push_back({
        "threshold_vertex_hardcap_10000.in",
        "hard-cap boundary case",
        "Push vertexProduct and triProduct near the hard cap transition with medium hull looseness",
        rotatePoly(gearPolygon(74, 1.00, 0.47, 0.02), 0.12),
        rotatePoly(gearPolygon(68, 0.90, 0.44, 0.04), 0.28),
        {3400, 3800, 2200, 600, false, 0, 0.31, 0.022, 1.30, 2.05},
        10000,
        3004
    });

    cases.push_back({
        "imbalance_large_small_10000.in",
        "size imbalance, one large concave and one tiny convex",
        "Exercise cases where answer quality matters more than raw polygon count symmetry",
        rotatePoly(gearPolygon(90, 1.20, 0.39, 0.02), 0.20),
        rotatePoly(affineScale(regularPolygon(16, 0.18, 0.07), 1.00, 1.35), 0.31),
        {4200, 3200, 2200, 400, false, 0, 0.28, 0.020, 1.25, 2.10},
        10000,
        4001
    });

    cases.push_back({
        "sliver_convex_10000.in",
        "convex route, elongated geometry",
        "Stress nearest-boundary lookup on thin rotated convex polygons",
        rotatePoly(affineScale(regularPolygon(28, 1.00, 0.02), 2.80, 0.26), 0.31),
        rotatePoly(affineScale(regularPolygon(24, 0.78, 0.11), 2.10, 0.22), -0.28),
        {1600, 7200, 900, 300, false, 0, 0.18, 0.0015, 1.10, 1.40},
        10000,
        4002
    });

    cases.push_back({
        "repeat_queries_50000.in",
        "duplicate-query stress for cache usefulness",
        "Measure whether the custom query cache is worth keeping if hidden repeats many vectors",
        rotatePoly(gearPolygon(50, 1.00, 0.41, 0.02), 0.15),
        rotatePoly(regularPolygon(40, 0.84, 0.05), 0.29),
        {6000, 35000, 7000, 2000, true, 128, 0.32, 0.010, 1.25, 1.90},
        50000,
        5001
    });

    cases.push_back({
        "nonrepeat_queries_50000.in",
        "non-repeated high-N stress",
        "Approximate the visible formal-round pattern where all queries are unique",
        rotatePoly(wavyPolygon(120, 1.00, 0.16, 7, 0.03, 13, 0.01), 0.18),
        rotatePoly(gearPolygon(52, 0.88, 0.36, 0.03), 0.27),
        {17000, 19000, 11000, 3000, false, 0, 0.31, 0.018, 1.28, 2.05},
        50000,
        5002
    });

    std::ofstream manifest(outDir / "manifest.tsv");
    manifest << "file\tqueries\tcoverage\tintent\n";

    for (const auto& tc : cases) {
        vector<Pt> queries = buildQueries(tc.A, tc.B, tc.recipe, tc.queries, tc.seed);
        writeCase(outDir / tc.fileName, tc.A, tc.B, queries);
        manifest << tc.fileName << '\t' << tc.queries << '\t' << tc.coverage << '\t' << tc.intent << '\n';
        std::cout << "generated " << tc.fileName << '\n';
    }

    return 0;
}
