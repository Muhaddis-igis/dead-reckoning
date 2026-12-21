#pragma once
// Graph view of the city's roads: road end points and bends are nodes, the
// straight pieces between them are edges. Roads that share a point (within
// one world unit) are connected there. Used to give emergency vehicles a
// deterministic route that follows the streets (Dijkstra's shortest path).
// Blocked roads are not forbidden (an incident may be on them) but cost more,
// so units drive around them when a reasonable alternative exists.
//
// Works for the 17-road built-in grid and for imported street networks with
// thousands of pieces (spatial hash for node merging, binary heap Dijkstra).

#include "models/Vehicle.h"

#include <QHash>
#include <QString>
#include <QStringList>
#include <vector>

namespace dr {

class City;

class RoadNetwork {
public:
    explicit RoadNetwork(const City& city);

    // Route from `from` to the road point nearest to `to`.
    // [CS-212: Objects as arguments and return values] objects in (const references), an object out
    Route route(const Point2D& from, const Point2D& to) const;

    // Nearest point on any road.
    Point2D snap(const Point2D& p) const;

    // IDs of the roads that share a point with roadId.
    QStringList connectedRoads(const QString& roadId) const;

    // Groups of road IDs that are connected to each other, largest first.
    std::vector<QStringList> components() const;

    std::size_t intersectionCount() const; // nodes shared by two or more roads
    std::size_t nodeCount() const { return m_nodes.size(); }

private:
    struct Edge {
        int a;
        int b;
        double weight; // length, multiplied when the road is blocked
        int road;      // index into m_roadIds
    };
    struct SnapResult {
        int edge = -1;
        Point2D point;
    };

    int nodeFor(const Point2D& p);
    static qint64 cellKey(qint64 cx, qint64 cy) { return (cx << 32) ^ (cy & 0xffffffff); }
    SnapResult nearest(const Point2D& p) const;
    std::vector<int> shortestPath(const SnapResult& start, const SnapResult& goal) const;

    std::vector<Point2D> m_nodes;
    std::vector<Edge> m_edges;
    std::vector<std::vector<int>> m_adjacent; // node -> edge indices
    std::vector<QString> m_roadIds;
    QHash<qint64, std::vector<int>> m_grid; // node lookup cells
};

} // namespace dr
