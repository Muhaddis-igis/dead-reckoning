#include "controllers/CityScenery.h"

#include "controllers/EntityPresenter.h"
#include "models/Building.h"
#include "models/City.h"
#include "models/Road.h"

#include <QSet>
#include <algorithm>
#include <cmath>

namespace dr::ui {

namespace {
using P = EntityPresenter;

QVariantMap rect(double wx, double wy, double w, double d)
{
    return {{QStringLiteral("x"), P::sceneX(wx + w / 2)}, {QStringLiteral("z"), P::sceneZ(wy + d / 2)},
            {QStringLiteral("w"), w}, {QStringLiteral("d"), d}};
}

QVariantMap point(double wx, double wy, double angle = 0.0)
{
    return {{QStringLiteral("x"), P::sceneX(wx)}, {QStringLiteral("z"), P::sceneZ(wy)},
            {QStringLiteral("angle"), angle}};
}

// Small deterministic pseudo-random sequence (same scenery on every run).
double hashNoise(int i)
{
    const double s = std::sin(i * 12.9898) * 43758.5453;
    return s - std::floor(s);
}

bool insideAnyBuilding(const City& city, double x, double y, double margin)
{
    for (const Building* b : city.all<Building>()) {
        const Rect2D& f = b->footprint();
        if (x > f.x() - margin && x < f.x() + f.width() + margin && y > f.y() - margin
            && y < f.y() + f.height() + margin)
            return true;
    }
    return false;
}
} // namespace

CityScenery CityScenery::build(const City& city)
{
    CityScenery s;
    QList<double> xs, ys;
    double halfRoad = 0.0;
    QList<Point2D> nodes;
    for (const Road* r : city.all<Road>()) {
        halfRoad = std::max(halfRoad, r->width() / 2.0);
        if (std::abs(r->start().x() - r->end().x()) < 0.5 && !xs.contains(r->start().x()))
            xs << r->start().x();
        if (std::abs(r->start().y() - r->end().y()) < 0.5 && !ys.contains(r->start().y()))
            ys << r->start().y();
        for (const Point2D& p : {r->start(), r->end()})
            if (std::none_of(nodes.begin(), nodes.end(), [&](const Point2D& n) { return distance(n, p) < 1; }))
                nodes << p;
    }
    std::sort(xs.begin(), xs.end());
    std::sort(ys.begin(), ys.end());

    // Sidewalk plates: one per block of the street grid, plus an outer ring.
    const double curb = halfRoad + 1.0;
    for (int i = 0; i + 1 < xs.size(); ++i)
        for (int j = 0; j + 1 < ys.size(); ++j)
            s.sidewalks << rect(xs[i] + curb, ys[j] + curb, xs[i + 1] - xs[i] - 2 * curb, ys[j + 1] - ys[j] - 2 * curb);
    if (!xs.isEmpty() && !ys.isEmpty()) {
        const double x0 = xs.first(), x1 = xs.last(), y0 = ys.first(), y1 = ys.last();
        const double ring = 22.0;
        s.sidewalks << rect(x0 - curb - ring, y0 - curb - ring, x1 - x0 + 2 * (curb + ring), ring);
        s.sidewalks << rect(x0 - curb - ring, y1 + curb, x1 - x0 + 2 * (curb + ring), ring);
        s.sidewalks << rect(x0 - curb - ring, y0 - curb, ring, y1 - y0 + 2 * curb);
        s.sidewalks << rect(x1 + curb, y0 - curb, ring, y1 - y0 + 2 * curb);

        // Parks just outside the grid (west strip, north and south greens).
        s.parks << rect(8, y0 + 20, x0 - curb - ring - 12, y1 - y0 - 40);
        s.parks << rect(x0 - curb - ring, y1 + curb + ring + 4, x1 - x0 + 2 * (curb + ring), 64);
        s.parks << rect(x0 - curb - ring, 18, x1 - x0 + 2 * (curb + ring), y0 - curb - ring - 22);
        s.water = rect(x1 + curb + ring + 34, -40, City::WorldWidth - (x1 + curb + ring + 34) + 60, City::WorldHeight + 80);
    }

    for (const Point2D& n : nodes) {
        QVariantMap m = point(n.x(), n.y());
        m[QStringLiteral("size")] = 2 * halfRoad + 2;
        s.intersections << m;
    }

    int seed = 1;
    for (const Road* r : city.all<Road>()) {
        const Point2D a = r->start(), b = r->end();
        const double len = r->length();
        if (len < 1.0)
            continue;
        const Point2D dir = (b - a) * (1.0 / len);
        const Point2D normal(-dir.y(), dir.x());
        const double angle = std::atan2(dir.y(), dir.x()) * 57.29577951308232;
        const double half = r->width() / 2.0;

        // Zebra crossings just before each intersection.
        for (const auto& [end, sign] : {std::pair<Point2D, double>{a, 1.0}, std::pair<Point2D, double>{b, -1.0}}) {
            const Point2D c = end + dir * (sign * (halfRoad + 10.0));
            QVariantMap m = point(c.x(), c.y(), angle);
            m[QStringLiteral("w")] = 12.0;
            m[QStringLiteral("d")] = r->width() - 2.0;
            s.crosswalks << m;
        }

        // Street lights on both sides, alternating, every ~95 units.
        const int count = std::max(1, int((len - 80.0) / 95.0));
        for (int k = 0; k <= count; ++k) {
            const double t = 40.0 + (len - 80.0) * (count ? double(k) / count : 0.5);
            const double side = (k % 2 == 0) ? 1.0 : -1.0;
            const Point2D p = a + dir * t + normal * (side * (half + 8.0));
            s.lamps << point(p.x(), p.y(), angle + (side > 0 ? -90.0 : 90.0));
        }

        // Parked cars along the curb where there is space.
        for (double t = 70.0; t < len - 70.0; t += 118.0) {
            ++seed;
            if (hashNoise(seed) < 0.45)
                continue;
            const double side = hashNoise(seed * 3) < 0.5 ? 1.0 : -1.0;
            const Point2D p = a + dir * t + normal * (side * (half - 5.0));
            QVariantMap m = point(p.x(), p.y(), angle);
            m[QStringLiteral("color")] = int(hashNoise(seed * 7) * 5.0);
            s.parkedCars << m;
        }
    }

    // Trees: rows inside the parks, plus small street trees on the sidewalks
    // wherever they do not collide with a building.
    auto addTree = [&](double x, double y) {
        ++seed;
        QVariantMap m = point(x, y);
        m[QStringLiteral("scale")] = 0.8 + 0.5 * hashNoise(seed);
        m[QStringLiteral("tone")] = int(hashNoise(seed * 5) * 3.0);
        s.trees << m;
    };
    for (const QVariant& v : s.parks) {
        const QVariantMap pk = v.toMap();
        const double w = pk[QStringLiteral("w")].toDouble(), d = pk[QStringLiteral("d")].toDouble();
        const double wx = pk[QStringLiteral("x")].toDouble() + City::WorldWidth / 2 - w / 2;
        const double wy = pk[QStringLiteral("z")].toDouble() + City::WorldHeight / 2 - d / 2;
        const double step = 34.0;
        for (double x = wx + 14; x < wx + w - 8; x += step)
            for (double y = wy + 14; y < wy + d - 8; y += step) {
                ++seed;
                if (hashNoise(seed) < 0.3)
                    continue;
                addTree(x + (hashNoise(seed * 11) - 0.5) * 12, y + (hashNoise(seed * 13) - 0.5) * 12);
            }
        // A couple of benches per park.
        for (int k = 1; k <= 3; ++k)
            s.benches << point(wx + w * k / 4.0, wy + d / 2.0, w > d ? 0.0 : 90.0);
    }
    for (int i = 0; i + 1 < xs.size(); ++i)
        for (int j = 0; j + 1 < ys.size(); ++j)
            for (double x = xs[i] + curb + 10; x < xs[i + 1] - curb - 5; x += 52) {
                for (double y : {ys[j] + curb + 9, ys[j + 1] - curb - 9})
                    if (!insideAnyBuilding(city, x, y, 6) && hashNoise(++seed) > 0.25)
                        addTree(x, y);
            }
    return s;
}

} // namespace dr::ui
