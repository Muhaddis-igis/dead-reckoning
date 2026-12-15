#pragma once
// Graph view of the city's roads: intersections are nodes, road segments are
// edges. Used to give emergency vehicles a simple, deterministic route that
// follows the streets (shortest path over at most a few dozen nodes).
// Blocked roads are not forbidden (an incident may be on them) but cost more,
// so units drive around them when a reasonable alternative exists.

#include "models/Vehicle.h"

#include <QString>
#include <QStringList>
#include <vector>

namespace dr {

class City;

class RoadNetwork {
public:
    explicit RoadNetwork(const City& city);

    // Route from `from` to the road point nearest to `to`.
    Route route(const Point2D& from, const Point2D& to) const;

    // Nearest point on any road.
    Point2D snap(const Point2D& p) const;

    // IDs of the roads that share an intersection with roadId.
    QStringList connectedRoads(const QString& roadId) const;

    std::size_t intersectionCount() const { return m_nodes.size(); }

private:
    struct Edge {
        int a;
        int b;
        double weight; // length, multiplied when the road is blocked
        QString roadId;
    };
    struct SnapResult {
        int edge = -1;
        Point2D point;
    };

    int nodeFor(const Point2D& p);
    SnapResult nearest(const Point2D& p) const;
    std::vector<int> shortestPath(const SnapResult& start, const SnapResult& goal) const;

    std::vector<Point2D> m_nodes;
    std::vector<Edge> m_edges;
    std::vector<std::vector<int>> m_adjacent; // node -> edge indices
};

} // namespace dr
