#include "models/UtilityFacility.h"
#include "models/Exceptions.h"

namespace dr {

UtilityFacility::UtilityFacility(QString id, QString name, ServiceType service,
                                 const Rect2D& footprint, int serviceRadius)
    : Building(std::move(id), std::move(name), BuildingType::Utility, footprint, 1),
      m_service(service), m_serviceRadius(serviceRadius)
{
}

UtilityFacility::UtilityFacility(QString id, QString name, ServiceType service, Ring outline, int serviceRadius)
    : Building(std::move(id), std::move(name), BuildingType::Utility, std::move(outline), 1),
      m_service(service), m_serviceRadius(serviceRadius)
{
}

QString UtilityFacility::typeLabel() const
{
    return QStringLiteral("%1 Utility").arg(toString(m_service));
}

QString UtilityFacility::statusSummary() const
{
    return QStringLiteral("%1 - %2, service %3")
        .arg(typeLabel(), toString(condition()),
             isOnline() ? QStringLiteral("online") : QStringLiteral("OFFLINE"));
}

std::unique_ptr<CityEntity> UtilityFacility::clone() const
{
    return std::make_unique<UtilityFacility>(*this);
}

bool UtilityFacility::acceptsIncident(EventType t) const
{
    if (t == EventType::InfrastructureFailure)
        return condition() == Condition::Normal || condition() == Condition::FireDamaged;
    return Building::acceptsIncident(t); // fall back to the parent rule for fire
}

void UtilityFacility::resolveIncident(EventType t)
{
    if (t == EventType::InfrastructureFailure)
        restore();
    else
        Building::resolveIncident(t); // explicit call of the overridden parent version
}

void UtilityFacility::fail()
{
    if (condition() == Condition::Failed)
        throw InvalidOperationError(QStringLiteral("%1 has already failed").arg(name()));
    setCondition(Condition::Failed);
}

void UtilityFacility::restore()
{
    if (condition() == Condition::Failed)
        setCondition(Condition::Normal);
}

QJsonObject UtilityFacility::toJson() const
{
    QJsonObject o = Building::toJson();
    o[QStringLiteral("class")] = QStringLiteral("UtilityFacility");
    o[QStringLiteral("service")] = toString(m_service);
    o[QStringLiteral("serviceRadius")] = m_serviceRadius;
    return o;
}

std::unique_ptr<UtilityFacility> UtilityFacility::fromJson(const QJsonObject& o)
{
    const QString id = o.value(QStringLiteral("id")).toString();
    const QString name = o.value(QStringLiteral("name")).toString();
    const ServiceType service = serviceTypeFromString(o.value(QStringLiteral("service")).toString());
    const int radius = o.value(QStringLiteral("serviceRadius")).toInt(200);
    Ring outline = readOutline(o);
    std::unique_ptr<UtilityFacility> u =
        outline.empty()
            ? std::make_unique<UtilityFacility>(id, name, service,
                                                Rect2D(o.value(QStringLiteral("left")).toDouble(),
                                                       o.value(QStringLiteral("top")).toDouble(),
                                                       o.value(QStringLiteral("width")).toDouble(),
                                                       o.value(QStringLiteral("height")).toDouble()),
                                                radius)
            : std::make_unique<UtilityFacility>(id, name, service, std::move(outline), radius);
    u->restoreState(conditionFromString(o.value(QStringLiteral("condition")).toString(QStringLiteral("Normal"))),
                    o.value(QStringLiteral("integrity")).toInt(100));
    return u;
}

} // namespace dr
