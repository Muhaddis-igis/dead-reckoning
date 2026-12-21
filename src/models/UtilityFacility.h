#pragma once
// Infrastructure building (power substation, water pumping station, telecom
// exchange). Multilevel inheritance: CityEntity -> Building -> UtilityFacility.
// Adds the ability to suffer an infrastructure failure.

#include "models/Building.h"

namespace dr {

// [CS-212: Inheritance] multilevel: CityEntity -> Building -> UtilityFacility
class UtilityFacility : public Building {
public:
    UtilityFacility(QString id, QString name, ServiceType service, const Rect2D& footprint,
                    int serviceRadius);
    UtilityFacility(QString id, QString name, ServiceType service, Ring outline, int serviceRadius);

    QString typeLabel() const override;
    QString statusSummary() const override;
    std::unique_ptr<CityEntity> clone() const override;
    bool acceptsIncident(EventType t) const override; // fire OR failure
    void resolveIncident(EventType t) override;
    QJsonObject toJson() const override;

    static std::unique_ptr<UtilityFacility> fromJson(const QJsonObject& obj);

    ServiceType service() const { return m_service; }
    int serviceRadius() const { return m_serviceRadius; }
    bool isOnline() const { return condition() != Condition::Failed && condition() != Condition::OnFire; }

    void fail();     // Normal -> Failed
    void restore();  // Failed -> Normal

private:
    ServiceType m_service;
    int m_serviceRadius;
};

} // namespace dr
