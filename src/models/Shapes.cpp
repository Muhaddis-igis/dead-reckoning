#include "models/Shapes.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace dr {

namespace {

Point2D projectOnSegment(const Point2D& p, const Point2D& a, const Point2D& b)
{
    const Point2D ab = b - a;
    const double len2 = ab.x() * ab.x() + ab.y() * ab.y();
    if (len2 <= 0.0)
        return a;
    const double t = std::clamp(((p.x() - a.x()) * ab.x() + (p.y() - a.y()) * ab.y()) / len2, 0.0, 1.0);
    return a + ab * t;
}

void simplifyRange(const Polyline& in, std::size_t first, std::size_t last, double tol, std::vector<bool>& keep)
{
    if (last <= first + 1)
        return;
    double worst = -1.0;
    std::size_t index = first;
    for (std::size_t i = first + 1; i < last; ++i) {
        const double d = distanceToSegment(in[i], in[first], in[last]);
        if (d > worst) {
            worst = d;
            index = i;
        }
    }
    if (worst > tol) {
        keep[index] = true;
        simplifyRange(in, first, index, tol, keep);
        simplifyRange(in, index, last, tol, keep);
    }
}

} // namespace

double pathLength(const Polyline& path)
{
    double len = 0.0;
    for (std::size_t i = 1; i < path.size(); ++i)
        len += distance(path[i - 1], path[i]);
    return len;
}

double distanceToPath(const Point2D& p, const Polyline& path)
{
    if (path.empty())
        return std::numeric_limits<double>::infinity();
    if (path.size() == 1)
        return distance(p, path.front());
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t i = 1; i < path.size(); ++i)
        best = std::min(best, distanceToSegment(p, path[i - 1], path[i]));
    return best;
}

Point2D projectOnPath(const Point2D& p, const Polyline& path)
{
    if (path.size() < 2)
        return path.empty() ? p : path.front();
    Point2D best = path.front();
    double bestDist = std::numeric_limits<double>::infinity();
    for (std::size_t i = 1; i < path.size(); ++i) {
        const Point2D q = projectOnSegment(p, path[i - 1], path[i]);
        const double d = distance(p, q);
        if (d < bestDist) {
            bestDist = d;
            best = q;
        }
    }
    return best;
}

Point2D pointAlong(const Polyline& path, double along)
{
    if (path.empty())
        return {};
    for (std::size_t i = 1; i < path.size(); ++i) {
        const double seg = distance(path[i - 1], path[i]);
        if (along <= seg && seg > 0.0)
            return path[i - 1] + (path[i] - path[i - 1]) * (std::max(0.0, along) / seg);
        along -= seg;
    }
    return path.back();
}

double signedArea(const Ring& ring)
{
    double a = 0.0;
    for (std::size_t i = 0, n = ring.size(); i < n; ++i) {
        const Point2D& p = ring[i];
        const Point2D& q = ring[(i + 1) % n];
        a += p.x() * q.y() - q.x() * p.y();
    }
    return a / 2.0;
}

double area(const Ring& ring)
{
    return std::abs(signedArea(ring));
}

bool pointInPolygon(const Point2D& p, const Ring& ring)
{
    bool inside = false;
    for (std::size_t i = 0, j = ring.size() - 1, n = ring.size(); i < n; j = i++) {
        const Point2D& a = ring[i];
        const Point2D& b = ring[j];
        if ((a.y() > p.y()) != (b.y() > p.y())
            && p.x() < (b.x() - a.x()) * (p.y() - a.y()) / (b.y() - a.y()) + a.x())
            inside = !inside;
    }
    return inside;
}

Rect2D boundsOf(const std::vector<Point2D>& points)
{
    if (points.empty())
        return {};
    double x0 = points.front().x(), x1 = x0, y0 = points.front().y(), y1 = y0;
    for (const Point2D& p : points) {
        x0 = std::min(x0, p.x());
        x1 = std::max(x1, p.x());
        y0 = std::min(y0, p.y());
        y1 = std::max(y1, p.y());
    }
    return {x0, y0, x1 - x0, y1 - y0};
}

double distanceToRing(const Point2D& p, const Ring& ring)
{
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0, n = ring.size(); i < n; ++i)
        best = std::min(best, distanceToSegment(p, ring[i], ring[(i + 1) % n]));
    return best;
}

Point2D interiorPoint(const Ring& ring)
{
    if (ring.size() < 3)
        return ring.empty() ? Point2D() : ring.front();
    // Area-weighted centroid.
    double a = 0.0, cx = 0.0, cy = 0.0;
    for (std::size_t i = 0, n = ring.size(); i < n; ++i) {
        const Point2D& p = ring[i];
        const Point2D& q = ring[(i + 1) % n];
        const double cross = p.x() * q.y() - q.x() * p.y();
        a += cross;
        cx += (p.x() + q.x()) * cross;
        cy += (p.y() + q.y()) * cross;
    }
    if (std::abs(a) > 1e-9) {
        const Point2D c(cx / (3.0 * a), cy / (3.0 * a));
        if (pointInPolygon(c, ring))
            return c;
    }
    // Concave shape with the centroid outside: middle of the widest chord
    // through the horizontal line at the centre of the bounding box.
    const Rect2D box = boundsOf(ring);
    Point2D best = box.center();
    double bestWidth = -1.0;
    for (int k = 1; k < 8; ++k) {
        const double y = box.y() + box.height() * k / 8.0;
        std::vector<double> xs;
        for (std::size_t i = 0, n = ring.size(); i < n; ++i) {
            const Point2D& p = ring[i];
            const Point2D& q = ring[(i + 1) % n];
            if ((p.y() > y) != (q.y() > y))
                xs.push_back(p.x() + (y - p.y()) * (q.x() - p.x()) / (q.y() - p.y()));
        }
        std::sort(xs.begin(), xs.end());
        for (std::size_t i = 0; i + 1 < xs.size(); i += 2) {
            if (xs[i + 1] - xs[i] > bestWidth) {
                bestWidth = xs[i + 1] - xs[i];
                best = Point2D((xs[i] + xs[i + 1]) / 2.0, y);
            }
        }
    }
    return best;
}

Polyline simplify(const Polyline& path, double tolerance)
{
    if (path.size() < 3 || tolerance <= 0.0)
        return path;
    std::vector<bool> keep(path.size(), false);
    keep.front() = keep.back() = true;
    simplifyRange(path, 0, path.size() - 1, tolerance, keep);
    Polyline out;
    for (std::size_t i = 0; i < path.size(); ++i)
        if (keep[i])
            out.push_back(path[i]);
    return out;
}

Ring cleanRing(const Ring& ring, double minGap)
{
    Ring out;
    for (const Point2D& p : ring)
        if (out.empty() || distance(out.back(), p) >= minGap)
            out.push_back(p);
    while (out.size() > 1 && distance(out.front(), out.back()) < minGap)
        out.pop_back();
    return out;
}

} // namespace dr
