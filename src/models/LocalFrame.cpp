#include "models/LocalFrame.h"

#include <cmath>

namespace dr {

namespace {
constexpr double kDegToRad = 0.017453292519943295;

QString hemisphere(double v, char pos, char neg)
{
    return QStringLiteral("%1 %2").arg(std::abs(v), 0, 'f', 5).arg(QLatin1Char(v >= 0 ? pos : neg));
}
} // namespace

LocalFrame::LocalFrame(Point2D reference, bool geographic, double metresPerSourceUnit, QString crsName,
                       Point2D worldAnchor)
    : m_valid(true), m_geographic(geographic), m_reference(reference),
      m_metresPerSourceUnit(metresPerSourceUnit > 0.0 ? metresPerSourceUnit : 1.0),
      m_crsName(std::move(crsName)), m_anchor(worldAnchor)
{
    computeScale();
}

void LocalFrame::computeScale()
{
    if (!m_geographic) {
        m_metresPerX = m_metresPerY = m_metresPerSourceUnit;
        return;
    }
    // Length of one degree on the WGS84 ellipsoid at the reference latitude.
    const double phi = m_reference.y() * kDegToRad;
    m_metresPerY = 111132.92 - 559.82 * std::cos(2 * phi) + 1.175 * std::cos(4 * phi) - 0.0023 * std::cos(6 * phi);
    m_metresPerX = 111412.84 * std::cos(phi) - 93.5 * std::cos(3 * phi) + 0.118 * std::cos(5 * phi);
}

Point2D LocalFrame::toWorld(const Point2D& s) const
{
    if (!m_valid)
        return s;
    const double east = (s.x() - m_reference.x()) * m_metresPerX;
    const double north = (s.y() - m_reference.y()) * m_metresPerY;
    return {m_anchor.x() + east * UnitsPerMetre, m_anchor.y() - north * UnitsPerMetre};
}

Point2D LocalFrame::toSource(const Point2D& w) const
{
    if (!m_valid)
        return w;
    const double east = (w.x() - m_anchor.x()) / UnitsPerMetre;
    const double north = (m_anchor.y() - w.y()) / UnitsPerMetre;
    return {m_reference.x() + east / m_metresPerX, m_reference.y() + north / m_metresPerY};
}

QString LocalFrame::describe(const Point2D& world) const
{
    if (!m_valid)
        return QStringLiteral("x %1, y %2").arg(qRound(world.x())).arg(qRound(world.y()));
    const Point2D s = toSource(world);
    if (m_geographic)
        return QStringLiteral("%1, %2").arg(hemisphere(s.y(), 'N', 'S'), hemisphere(s.x(), 'E', 'W'));
    return QStringLiteral("E %1, N %2").arg(s.x(), 0, 'f', 1).arg(s.y(), 0, 'f', 1);
}

QString LocalFrame::describeReference() const
{
    return m_valid ? describe(m_anchor) : QString();
}

QJsonObject LocalFrame::toJson() const
{
    if (!m_valid)
        return {};
    return {{QStringLiteral("refX"), m_reference.x()},
            {QStringLiteral("refY"), m_reference.y()},
            {QStringLiteral("geographic"), m_geographic},
            {QStringLiteral("metresPerSourceUnit"), m_metresPerSourceUnit},
            {QStringLiteral("crs"), m_crsName},
            {QStringLiteral("anchorX"), m_anchor.x()},
            {QStringLiteral("anchorY"), m_anchor.y()}};
}

LocalFrame LocalFrame::fromJson(const QJsonObject& o)
{
    if (o.isEmpty())
        return {};
    return LocalFrame(Point2D(o.value(QStringLiteral("refX")).toDouble(), o.value(QStringLiteral("refY")).toDouble()),
                      o.value(QStringLiteral("geographic")).toBool(),
                      o.value(QStringLiteral("metresPerSourceUnit")).toDouble(1.0),
                      o.value(QStringLiteral("crs")).toString(),
                      Point2D(o.value(QStringLiteral("anchorX")).toDouble(), o.value(QStringLiteral("anchorY")).toDouble()));
}

} // namespace dr
