#pragma once
// Shared enumerations of the simulation domain and their text conversions.
// Kept in one place so the GUI, the JSON layer and the rules agree on names.

#include <QString>

namespace dr {

enum class EntityKind { Building, Road, Vehicle };

enum class BuildingType { Residential, Commercial, Office, Hospital, FireStation, Utility };

enum class ServiceType { Power, Water, Telecom };

// Physical condition of a city entity. Not every value applies to every kind.
enum class Condition { Normal, OnFire, FireDamaged, Accident, Damaged, Failed };

enum class VehicleStatus { Available, Responding, AtScene, Returning };

// Types of recorded events. The first three are incidents.
// [CS-212: Flow control and composite data types] scoped enumeration
enum class EventType { Fire, Accident, InfrastructureFailure, Dispatch, Arrival, Resolution, Return };

enum class IncidentStatus { Active, Responding, Resolved };

// How strongly a responder is suited to an incident type.
enum class ResponseRole { None, Support, Primary };

// Function overloading: one name, resolved by the argument type.
// [CS-212: Function overloading and overriding] one name, eight overloads chosen by the argument type
QString toString(EntityKind v);
QString toString(BuildingType v);
QString toString(ServiceType v);
QString toString(Condition v);
QString toString(VehicleStatus v);
QString toString(EventType v);
QString toString(IncidentStatus v);
QString toString(ResponseRole v);

// Parsing used by the JSON layer. Throws dr::PersistenceError on unknown text.
BuildingType buildingTypeFromString(const QString& s);
ServiceType serviceTypeFromString(const QString& s);
Condition conditionFromString(const QString& s);
VehicleStatus vehicleStatusFromString(const QString& s);
EventType eventTypeFromString(const QString& s);
IncidentStatus incidentStatusFromString(const QString& s);

bool isIncidentType(EventType t);

} // namespace dr
