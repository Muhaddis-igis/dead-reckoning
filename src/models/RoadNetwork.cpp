#include "models/RoadNetwork.h"

#include "models/City.h"
#include "models/Road.h"

#include <QSet>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>

namespace dr {

namespace {
constexpr double kBlockedPenalty = 6.0;
constexpr double kMergeDistance = 1.0; // world units: shared intersection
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
        m_roadIds.push_back(r->id());
        const int road = int(m_roadIds.size()) - 1;
        const double factor = r->isBlocked() ? kBlockedPenalty : 1.0;
        const Polyline& path = r->path();
        int prev = nodeFor(path.front());
        for (std::size_t i = 1; i < path.size(); ++i) {
            const int next = nodeFor(path[i]);
            if (next == prev)
                continue;
            m_edges.push_back(Edge{prev, next, distance(m_nodes[std::size_t(prev)], m_nodes[std::size_t(next)]) * factor, road});
            const int e = int(m_edges.size()) - 1;
            m_adjacent[std::size_t(prev)].push_back(e);
            m_adjacent[std::size_t(next)].push_back(e);
            prev = next;
        }
    }
}

int RoadNetwork::nodeFor(const Point2D& p)
{
    const qint64 cx = qint64(std::floor(p.x() / kMergeDistance));
    const qint64 cy = qint64(std::floor(p.y() / kMergeDistance));
    for (qint64 dx = -1; dx <= 1; ++dx)
        for (qint64 dy = -1; dy <= 1; ++dy) {
            const auto it = m_grid.constFind(cellKey(cx + dx, cy + dy));
            if (it == m_grid.constEnd())
                continue;
            for (int n : *it)
                if (distance(m_nodes[std::size_t(n)], p) < kMergeDistance)
                    return n;
        }
    m_nodes.push_back(p);
    m_adjacent.emplace_back();
    const int n = int(m_nodes.size()) - 1;
    m_grid[cellKey(cx, cy)].push_back(n);
    return n;
}

std::size_t RoadNetwork::intersectionCount() const
{
    // Nodes that are not just a bend in the middle of one road.
    std::size_t n = 0;
    for (std::size_t i = 0; i < m_nodes.size(); ++i) {
        QSet<int> roads;
        for (int e : m_adjacent[i])
            roads.insert(m_edges[std::size_t(e)].road);
        if (roads.size() >= 2)
            ++n;
    }
    return n;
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

    using Item = std::pair<double, int>; // (distance, node), smallest first
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> queue;

    const Edge& se = m_edges[std::size_t(start.edge)];
    for (int node : {se.a, se.b}) {
        const double d = distance(start.point, m_nodes[std::size_t(node)]);
        if (d < dist[std::size_t(node)]) {
            dist[std::size_t(node)] = d;
            queue.emplace(d, node);
        }
    }

    while (!queue.empty()) {
        const auto [d, u] = queue.top();
        queue.pop();
        if (d > dist[std::size_t(u)])
            continue; // stale entry
        for (int ei : m_adjacent[std::size_t(u)]) {
            const Edge& e = m_edges[std::size_t(ei)];
            const int v = (e.a == u) ? e.b : e.a;
            if (d + e.weight < dist[std::size_t(v)]) {
                dist[std::size_t(v)] = d + e.weight;
                prev[std::size_t(v)] = u;
                queue.emplace(dist[std::size_t(v)], v);
            }
        }
    }

    // Finish through whichever end of the goal piece is cheaper.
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
    // Same piece and the direct way is shorter: no intersections needed.
    if (start.edge == goal.edge && distance(start.point, goal.point) <= best)
        return {};
    if (end < 0)
        return {}; // goal not reachable from the start (separate networks)

    std::vector<int> path;
    for (int v = end; v >= 0; v = prev[std::size_t(v)])
        path.push_back(v);
    return {path.rbegin(), path.rend()};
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
        if (m_roadIds[std::size_t(e.road)] != roadId)
            continue;
        for (int node : {e.a, e.b})
            for (int ei : m_adjacent[std::size_t(node)]) {
                const QString& other = m_roadIds[std::size_t(m_edges[std::size_t(ei)].road)];
                if (other != roadId && !out.contains(other))
                    out << other;
            }
    }
    out.sort();
    return out;
}

std::vector<QStringList> RoadNetwork::components() const
{
    // Flood fill over nodes; a road belongs to the component of its edges.
    std::vector<int> comp(m_nodes.size(), -1);
    int count = 0;
    for (std::size_t s = 0; s < m_nodes.size(); ++s) {
        if (comp[s] >= 0)
            continue;
        std::vector<int> stack{int(s)};
        comp[s] = count;
        while (!stack.empty()) {
            const int u = stack.back();
            stack.pop_back();
            for (int ei : m_adjacent[std::size_t(u)]) {
                const Edge& e = m_edges[std::size_t(ei)];
                const int v = (e.a == u) ? e.b : e.a;
                if (comp[std::size_t(v)] < 0) {
                    comp[std::size_t(v)] = count;
                    stack.push_back(v);
                }
            }
        }
        ++count;
    }
    std::vector<QStringList> groups(static_cast<std::size_t>(count));
    std::vector<bool> seen(m_roadIds.size(), false);
    for (const Edge& e : m_edges)
        if (!seen[std::size_t(e.road)]) {
            seen[std::size_t(e.road)] = true;
            groups[std::size_t(comp[std::size_t(e.a)])] << m_roadIds[std::size_t(e.road)];
        }
    std::vector<QStringList> out;
    for (QStringList& g : groups)
        if (!g.isEmpty())
            out.push_back(std::move(g));
    std::stable_sort(out.begin(), out.end(), [](const QStringList& a, const QStringList& b) { return a.size() > b.size(); });
    return out;
}

} // namespace dr
