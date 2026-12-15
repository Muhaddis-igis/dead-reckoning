#include "models/RoadNetwork.h"

#include "models/City.h"
#include "models/Road.h"

#include <limits>

namespace dr {

namespace {
constexpr double kBlockedPenalty = 6.0;
constexpr double kInf = std::numeric_limits<double>::infinity();

Point2D projectOnSegment(const Point2D& p, const Point2D& a, const Point2D& b)
{
    const Point2D ab = b - a;
    const double len2 = ab.x() * ab.x() + ab.y() * ab.y();
    if (len2 <= 0.0)
        return a;
    double t = ((p.x() - a.x()) * ab.x() + (p.y() - a.y()) * ab.y()) / len2;
    t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    return a + ab * t;
}
} // namespace

RoadNetwork::RoadNetwork(const City& city)
{
    for (const Road* r : city.all<Road>()) {
        const int a = nodeFor(r->start());
        const int b = nodeFor(r->end());
        const double w = r->length() * (r->isBlocked() ? kBlockedPenalty : 1.0);
        m_edges.push_back(Edge{a, b, w, r->id()});
        const int e = int(m_edges.size()) - 1;
        m_adjacent[std::size_t(a)].push_back(e);
        m_adjacent[std::size_t(b)].push_back(e);
    }
}

int RoadNetwork::nodeFor(const Point2D& p)
{
    for (std::size_t i = 0; i < m_nodes.size(); ++i)
        if (distance(m_nodes[i], p) < 1.0) // shared intersection
            return int(i);
    m_nodes.push_back(p);
    m_adjacent.emplace_back();
    return int(m_nodes.size()) - 1;
}

RoadNetwork::SnapResult RoadNetwork::nearest(const Point2D& p) const
{
    SnapResult best;
    double bestDist = kInf;
    for (std::size_t i = 0; i < m_edges.size(); ++i) {
        const Edge& e = m_edges[i];
        const Point2D q = projectOnSegment(p, m_nodes[std::size_t(e.a)], m_nodes[std::size_t(e.b)]);
        const double d = distance(p, q);
        if (d < bestDist) {
            bestDist = d;
            best = SnapResult{int(i), q};
        }
    }
    return best;
}

Point2D RoadNetwork::snap(const Point2D& p) const
{
    const SnapResult s = nearest(p);
    return s.edge < 0 ? p : s.point;
}

std::vector<int> RoadNetwork::shortestPath(const SnapResult& start, const SnapResult& goal) const
{
    const std::size_t n = m_nodes.size();
    std::vector<double> dist(n, kInf);
    std::vector<int> prev(n, -1);
    std::vector<bool> done(n, false);

    const Edge& se = m_edges[std::size_t(start.edge)];
    for (int node : {se.a, se.b})
        dist[std::size_t(node)] = distance(start.point, m_nodes[std::size_t(node)]);

    // Plain O(n^2) Dijkstra: the network has only a handful of intersections.
    for (std::size_t iter = 0; iter < n; ++iter) {
        int u = -1;
        for (std::size_t i = 0; i < n; ++i)
            if (!done[i] && (u < 0 || dist[i] < dist[std::size_t(u)]))
                u = int(i);
        if (u < 0 || dist[std::size_t(u)] == kInf)
            break;
        done[std::size_t(u)] = true;
        for (int ei : m_adjacent[std::size_t(u)]) {
            const Edge& e = m_edges[std::size_t(ei)];
            const int v = (e.a == u) ? e.b : e.a;
            if (dist[std::size_t(u)] + e.weight < dist[std::size_t(v)]) {
                dist[std::size_t(v)] = dist[std::size_t(u)] + e.weight;
                prev[std::size_t(v)] = u;
            }
        }
    }

    // Finish through whichever end of the goal road is cheaper.
    const Edge& ge = m_edges[std::size_t(goal.edge)];
    int end = -1;
    double best = kInf;
    for (int node : {ge.a, ge.b}) {
        const double c = dist[std::size_t(node)] + distance(m_nodes[std::size_t(node)], goal.point);
        if (c < best) {
            best = c;
            end = node;
        }
    }
    // Same road and the direct way is shorter: no intersections needed.
    if (start.edge == goal.edge && distance(start.point, goal.point) <= best)
        return {};

    std::vector<int> path;
    for (int v = end; v >= 0; v = prev[std::size_t(v)])
        path.insert(path.begin(), v);
    return path;
}

Route RoadNetwork::route(const Point2D& from, const Point2D& to) const
{
    if (m_edges.empty())
        return {from, to};
    const SnapResult start = nearest(from);
    const SnapResult goal = nearest(to);

    Route r{from, start.point};
    for (int node : shortestPath(start, goal))
        r.push_back(m_nodes[std::size_t(node)]);
    r.push_back(goal.point);

    // Drop zero-length steps.
    Route clean;
    for (const Point2D& p : r)
        if (clean.empty() || distance(clean.back(), p) > 0.5)
            clean.push_back(p);
    if (clean.size() == 1)
        clean.push_back(clean.front());
    return clean;
}

QStringList RoadNetwork::connectedRoads(const QString& roadId) const
{
    QStringList out;
    for (const Edge& e : m_edges) {
        if (e.roadId != roadId)
            continue;
        for (int node : {e.a, e.b})
            for (int ei : m_adjacent[std::size_t(node)])
                if (m_edges[std::size_t(ei)].roadId != roadId && !out.contains(m_edges[std::size_t(ei)].roadId))
                    out << m_edges[std::size_t(ei)].roadId;
    }
    out.sort();
    return out;
}

} // namespace dr
