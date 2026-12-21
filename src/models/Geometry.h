#pragma once
// Small value types for the simulated city's 2D coordinate system
// (world units, origin top-left). Demonstrates operator overloading and
// friend functions on simple classes.

#include <QDebug>
#include <cmath>

namespace dr {

// [CS-212: Classes and objects] value class: private data, public interface
class Point2D {
public:
    constexpr Point2D() = default;
    constexpr Point2D(double x, double y) : m_x(x), m_y(y) {}

    constexpr double x() const { return m_x; }
    constexpr double y() const { return m_y; }

    // [CS-212: Operator overloading] vector arithmetic on points
    Point2D operator+(const Point2D& o) const { return {m_x + o.m_x, m_y + o.m_y}; }
    Point2D operator-(const Point2D& o) const { return {m_x - o.m_x, m_y - o.m_y}; }
    Point2D operator*(double k) const { return {m_x * k, m_y * k}; }
    Point2D& operator+=(const Point2D& o)
    {
        m_x += o.m_x;
        m_y += o.m_y;
        return *this;
    }
    bool operator==(const Point2D& o) const { return m_x == o.m_x && m_y == o.m_y; }
    bool operator!=(const Point2D& o) const { return !(*this == o); }

    double length() const { return std::hypot(m_x, m_y); }

    // Friend functions: free functions with access to private members.
    // [CS-212: Friend functions and friend classes] friend function reads the private coordinates
    friend double distance(const Point2D& a, const Point2D& b)
    {
        return std::hypot(a.m_x - b.m_x, a.m_y - b.m_y);
    }
    // [CS-212: Friend functions and friend classes] friend output operator
    friend QDebug operator<<(QDebug dbg, const Point2D& p)
    {
        QDebugStateSaver saver(dbg);
        dbg.nospace() << "(" << p.m_x << ", " << p.m_y << ")";
        return dbg;
    }

private:
    double m_x = 0.0;
    double m_y = 0.0;
};

// Axis-aligned rectangle used for building footprints.
class Rect2D {
public:
    constexpr Rect2D() = default;
    constexpr Rect2D(double x, double y, double w, double h) : m_x(x), m_y(y), m_w(w), m_h(h) {}

    constexpr double x() const { return m_x; }
    constexpr double y() const { return m_y; }
    constexpr double width() const { return m_w; }
    constexpr double height() const { return m_h; }
    Point2D topLeft() const { return {m_x, m_y}; }
    Point2D center() const { return {m_x + m_w / 2.0, m_y + m_h / 2.0}; }

    bool contains(const Point2D& p) const
    {
        return p.x() >= m_x && p.x() <= m_x + m_w && p.y() >= m_y && p.y() <= m_y + m_h;
    }

private:
    double m_x = 0.0, m_y = 0.0, m_w = 0.0, m_h = 0.0;
};

// Shortest distance from point p to the segment a-b (used for road picking).
// [CS-212: Procedural programming] procedural helper: inputs in, result out
inline double distanceToSegment(const Point2D& p, const Point2D& a, const Point2D& b)
{
    const Point2D ab = b - a;
    const double len2 = ab.x() * ab.x() + ab.y() * ab.y();
    if (len2 <= 0.0)
        return distance(p, a);
    double t = ((p.x() - a.x()) * ab.x() + (p.y() - a.y()) * ab.y()) / len2;
    t = std::fmax(0.0, std::fmin(1.0, t));
    return distance(p, a + ab * t);
}

} // namespace dr
