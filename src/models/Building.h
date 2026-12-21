#pragma once
// A building on a city block. Fire incidents target buildings.
// Built-in buildings are rectangles; imported buildings keep their mapped
// polygon outline (the rectangle is then its bounding box).

#include "models/CityEntity.h"
#include "models/Shapes.h"

namespace dr {

// [CS-212: Inheritance] CityEntity -> Building
class Building : public CityEntity {
public:
    Building(QString id, QString name, BuildingType type, const Rect2D& footprint, int floors = 2);
    Building(QString id, QString name, BuildingType type, Ring outline, int floors = 2);

    // --- CityEntity interface (overridden behaviour) --------------------
    EntityKind kind() const override { return EntityKind::Building; }
    QString typeLabel() const override { return toString(m_type); }
    Condition condition() const override { return m_condition; }
    QString statusSummary() const override;
    bool contains(const Point2D& p) const override;
    std::unique_ptr<CityEntity> clone() const override;
    bool acceptsIncident(EventType t) const override;
    void resolveIncident(EventType t) override; // fire put out -> fire damaged
    QJsonObject toJson() const override;

    static std::unique_ptr<Building> fromJson(const QJsonObject& obj);

    // --- building-specific operations ------------------------------------
    BuildingType buildingType() const { return m_type; }
    const Rect2D& footprint() const { return m_footprint; } // bounding box for outlines
    const Ring& outline() const { return m_outline; }       // empty for rectangles
    bool hasOutline() const { return !m_outline.empty(); }
    int floors() const { return m_floors; }
    int integrity() const { return m_integrity; } // 0..100 %

    // [CS-212: Classes and objects] encapsulation: the object's state changes only through its member functions
    void ignite(int severity);   // Normal/FireDamaged -> OnFire, loses integrity
    void extinguish();           // OnFire -> FireDamaged
    void applyDamage(int percent);

protected:
    void setCondition(Condition c) { m_condition = c; }
    void restoreState(Condition c, int integrity);
    void writeBuildingFields(QJsonObject& o) const;
    static Ring readOutline(const QJsonObject& o); // empty when the JSON has none

private:
    // [CS-212: Classes and objects] private data members
    BuildingType m_type;
    Ring m_outline;
    Rect2D m_footprint;
    int m_floors;
    Condition m_condition = Condition::Normal;
    int m_integrity = 100;
};

} // namespace dr
