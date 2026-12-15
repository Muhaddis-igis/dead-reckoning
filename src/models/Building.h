#pragma once
// A building on a city block. Fire incidents target buildings.

#include "models/CityEntity.h"

namespace dr {

class Building : public CityEntity {
public:
    Building(QString id, QString name, BuildingType type, const Rect2D& footprint, int floors = 2);

    // --- CityEntity interface (overridden behaviour) --------------------
    EntityKind kind() const override { return EntityKind::Building; }
    QString typeLabel() const override { return toString(m_type); }
    Condition condition() const override { return m_condition; }
    QString statusSummary() const override;
    bool contains(const Point2D& p) const override { return m_footprint.contains(p); }
    std::unique_ptr<CityEntity> clone() const override;
    bool acceptsIncident(EventType t) const override;
    void resolveIncident(EventType t) override; // fire put out -> fire damaged
    QJsonObject toJson() const override;

    static std::unique_ptr<Building> fromJson(const QJsonObject& obj);

    // --- building-specific operations ------------------------------------
    BuildingType buildingType() const { return m_type; }
    const Rect2D& footprint() const { return m_footprint; }
    int floors() const { return m_floors; }
    int integrity() const { return m_integrity; } // 0..100 %

    void ignite(int severity);   // Normal/FireDamaged -> OnFire, loses integrity
    void extinguish();           // OnFire -> FireDamaged
    void applyDamage(int percent);

protected:
    void setCondition(Condition c) { m_condition = c; }
    void restoreState(Condition c, int integrity);
    void writeBuildingFields(QJsonObject& o) const;

private:
    BuildingType m_type;
    Rect2D m_footprint;
    int m_floors;
    Condition m_condition = Condition::Normal;
    int m_integrity = 100;
};

} // namespace dr
