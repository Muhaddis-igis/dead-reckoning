#pragma once
// A straight road segment between two intersections. Road accidents target roads.

#include "models/CityEntity.h"

namespace dr {

class Road : public CityEntity {
public:
    Road(QString id, QString name, const Point2D& start, const Point2D& end, int lanes = 2);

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

    Point2D start() const { return m_start; }
    Point2D end() const { return m_end; }
    int lanes() const { return m_lanes; }
    double width() const { return 14.0 + 6.0 * m_lanes; } // world units
    double length() const { return distance(m_start, m_end); }
    bool isBlocked() const { return m_blocked; }

    void recordAccident(); // Normal -> Accident, road blocked
    void recordDamage();   // Normal -> Damaged (infrastructure failure), road blocked
    void clear();          // Accident -> Normal, road reopened

private:
    Point2D m_start;
    Point2D m_end;
    int m_lanes;
    Condition m_condition = Condition::Normal;
    bool m_blocked = false;
};

} // namespace dr
