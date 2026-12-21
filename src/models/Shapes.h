#pragma once
// Polyline and polygon helpers for roads and building footprints that come
// from real map data (GeoPackage import). The built-in city still uses
// straight roads and rectangles, which are just the simplest cases.

#include "models/Geometry.h"

#include <vector>

namespace dr {

using Polyline = std::vector<Point2D>; // open line: road centre line, vehicle route
using Ring = std::vector<Point2D>;     // closed polygon outline, first point not repeated

// [CS-212: Procedural programming] free functions on plain data (vectors of points); no object state
double pathLength(const Polyline& path);
double distanceToPath(const Point2D& p, const Polyline& path);
// Nearest point on the path to p.
Point2D projectOnPath(const Point2D& p, const Polyline& path);
// Point at distance `along` from the start of the path (clamped).
Point2D pointAlong(const Polyline& path, double along);

// Signed area (positive when the ring runs counter-clockwise in a y-up frame).
double signedArea(const Ring& ring);
double area(const Ring& ring);
bool pointInPolygon(const Point2D& p, const Ring& ring);
Rect2D boundsOf(const std::vector<Point2D>& points);
// Distance from p to the nearest edge of the ring.
double distanceToRing(const Point2D& p, const Ring& ring);
// A point well inside the polygon (centroid when it is inside, otherwise the
// middle of the widest horizontal chord). Used to place labels and effects.
Point2D interiorPoint(const Ring& ring);

// Douglas-Peucker simplification; keeps the first and last point.
Polyline simplify(const Polyline& path, double tolerance);
// Removes consecutive points closer than minGap (and a repeated closing point).
Ring cleanRing(const Ring& ring, double minGap);

} // namespace dr
