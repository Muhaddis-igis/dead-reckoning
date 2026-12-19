#pragma once
// A road section between two intersections. In the built-in city every road
// is a straight segment; imported roads follow their mapped centre line
// (a polyline). Road accidents and road damage target roads.

#include "models/CityEntity.h"
#include "models/Shapes.h"

namespace dr {

class Road : public CityEntity {
public:
    Road(QString id, QString name, const Point2D& start, const Point2D& end, int lanes = 2);
    Road(QString id, QString name, Polyline path, int lanes = 2, QString category = QString());

    EntityKind kind() const override { return EntityKind::Road; }
    QString typeLabel() const override;
    Condition condition() const override { return m_condition; }
    QString statusSummary() const override;
    bool contains(const Point2D& p) const override;
    std::unique_ptr<CityEntity> clone() const override;
    bool acceptsIncident(EventType t) const override;
    void resolveIncident(EventType t) override; // accident cleared -> reopened
    QJsonObject toJson() const override;

    static std::unique_ptr<Road> fromJson(const QJsonObject& obj);

    const Polyline& path() const { return m_path; }
    Point2D start() const { return m_path.front(); }
    Point2D end() const { return m_path.back(); }
    int lanes() const { return m_lanes; }
    const QString& category() const { return m_category; } // e.g. "residential" from the map data
    double width() const { return 14.0 + 6.0 * m_lanes; } // world units
    double length() const { return m_length; }
    bool isBlocked() const { return m_blocked; }

    void recordAccident(); // Normal -> Accident, road blocked
    void recordDamage();   // Normal -> Damaged (infrastructure failure), road blocked
    void clear();          // Accident -> Normal, road reopened

private:
    Polyline m_path; // at least two points
    double m_length;
    int m_lanes;
    QString m_category;
    Condition m_condition = Condition::Normal;
    bool m_blocked = false;
};

} // namespace dr
