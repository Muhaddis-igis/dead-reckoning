#include "models/Types.h"
#include "models/Exceptions.h"

namespace dr {

// [CS-212: Namespaces] anonymous namespace: the helper is visible in this file only
namespace {
// Function template: reverse lookup shared by every enum parser below.
// [CS-212: Arrays, strings and functions] array passed by reference; its size N is deduced
// [CS-212: Templates and container classes] function template shared by every enum parser
template <typename Enum, std::size_t N>
Enum parseEnum(const QString& text, const Enum (&values)[N], const char* what)
{
    for (Enum v : values) {
        if (toString(v).compare(text, Qt::CaseInsensitive) == 0)
            return v;
    }
    throw PersistenceError(QStringLiteral("Unknown %1 '%2'").arg(QLatin1String(what), text));
}
} // namespace

QString toString(EntityKind v)
{
    switch (v) {
    case EntityKind::Building: return QStringLiteral("Building");
    case EntityKind::Road:     return QStringLiteral("Road");
    case EntityKind::Vehicle:  return QStringLiteral("Vehicle");
    }
    return {};
}

QString toString(BuildingType v)
{
    switch (v) {
    case BuildingType::Residential: return QStringLiteral("Residential");
    case BuildingType::Commercial:  return QStringLiteral("Commercial");
    case BuildingType::Office:      return QStringLiteral("Office");
    case BuildingType::Hospital:    return QStringLiteral("Hospital");
    case BuildingType::FireStation: return QStringLiteral("Fire Station");
    case BuildingType::Utility:     return QStringLiteral("Utility");
    }
    return {};
}

QString toString(ServiceType v)
{
    switch (v) {
    case ServiceType::Power:   return QStringLiteral("Power");
    case ServiceType::Water:   return QStringLiteral("Water");
    case ServiceType::Telecom: return QStringLiteral("Telecom");
    }
    return {};
}

QString toString(Condition v)
{
    switch (v) {
    case Condition::Normal:      return QStringLiteral("Normal");
    case Condition::OnFire:      return QStringLiteral("On Fire");
    case Condition::FireDamaged: return QStringLiteral("Fire Damaged");
    case Condition::Accident:    return QStringLiteral("Accident");
    case Condition::Damaged:     return QStringLiteral("Damaged");
    case Condition::Failed:      return QStringLiteral("Failed");
    }
    return {};
}

QString toString(VehicleStatus v)
{
    switch (v) {
    case VehicleStatus::Available:  return QStringLiteral("Available");
    case VehicleStatus::Responding: return QStringLiteral("Responding");
    case VehicleStatus::AtScene:    return QStringLiteral("At Scene");
    case VehicleStatus::Returning:  return QStringLiteral("Returning");
    }
    return {};
}

QString toString(EventType v)
{
    switch (v) {
    case EventType::Fire:                  return QStringLiteral("Fire");
    case EventType::Accident:              return QStringLiteral("Road Accident");
    case EventType::InfrastructureFailure: return QStringLiteral("Infrastructure Failure");
    case EventType::Dispatch:              return QStringLiteral("Dispatch");
    case EventType::Arrival:               return QStringLiteral("Arrival");
    case EventType::Resolution:            return QStringLiteral("Resolution");
    case EventType::Return:                return QStringLiteral("Return to Base");
    }
    return {};
}

QString toString(IncidentStatus v)
{
    switch (v) {
    case IncidentStatus::Active:     return QStringLiteral("Active");
    case IncidentStatus::Responding: return QStringLiteral("Responding");
    case IncidentStatus::Resolved:   return QStringLiteral("Resolved");
    }
    return {};
}

QString toString(ResponseRole v)
{
    switch (v) {
    case ResponseRole::None:    return QStringLiteral("None");
    case ResponseRole::Support: return QStringLiteral("Support");
    case ResponseRole::Primary: return QStringLiteral("Primary");
    }
    return {};
}

BuildingType buildingTypeFromString(const QString& s)
{
    // [CS-212: Arrays, strings and functions] static array of enum values
    static const BuildingType all[] = {BuildingType::Residential, BuildingType::Commercial,
                                       BuildingType::Office,      BuildingType::Hospital,
                                       BuildingType::FireStation, BuildingType::Utility};
    return parseEnum(s, all, "building type");
}

ServiceType serviceTypeFromString(const QString& s)
{
    static const ServiceType all[] = {ServiceType::Power, ServiceType::Water, ServiceType::Telecom};
    return parseEnum(s, all, "service type");
}

Condition conditionFromString(const QString& s)
{
    static const Condition all[] = {Condition::Normal, Condition::OnFire, Condition::FireDamaged,
                                    Condition::Accident, Condition::Damaged, Condition::Failed};
    return parseEnum(s, all, "condition");
}

VehicleStatus vehicleStatusFromString(const QString& s)
{
    static const VehicleStatus all[] = {VehicleStatus::Available, VehicleStatus::Responding,
                                        VehicleStatus::AtScene, VehicleStatus::Returning};
    return parseEnum(s, all, "vehicle status");
}

EventType eventTypeFromString(const QString& s)
{
    static const EventType all[] = {EventType::Fire, EventType::Accident,
                                    EventType::InfrastructureFailure, EventType::Dispatch,
                                    EventType::Arrival, EventType::Resolution, EventType::Return};
    return parseEnum(s, all, "event type");
}

IncidentStatus incidentStatusFromString(const QString& s)
{
    static const IncidentStatus all[] = {IncidentStatus::Active, IncidentStatus::Responding,
                                         IncidentStatus::Resolved};
    return parseEnum(s, all, "incident status");
}

bool isIncidentType(EventType t)
{
    return t == EventType::Fire || t == EventType::Accident
        || t == EventType::InfrastructureFailure;
}

} // namespace dr
