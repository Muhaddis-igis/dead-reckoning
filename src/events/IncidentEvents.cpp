#include "events/IncidentEvents.h"

#include "models/Building.h"
#include "models/Exceptions.h"
#include "models/Road.h"
#include "models/UtilityFacility.h"

namespace dr {

namespace {
// Function template: checked downcast with a readable error.
template <typename T>
T& requireKind(CityEntity& e, const char* expected)
{
    if (auto* p = dynamic_cast<T*>(&e))
        return *p;
    throw InvalidTargetError(QStringLiteral("%1 is not a %2").arg(e.name(), QLatin1String(expected)));
}
} // namespace

// [CS-212: Polymorphism and abstract classes] the fire-specific hook
void FireEvent::applyEffect(CityEntity& target) const
{
    requireKind<Building>(target, "building").ignite(severity());
}

void AccidentEvent::applyEffect(CityEntity& target) const
{
    requireKind<Road>(target, "road").recordAccident();
}

void InfrastructureFailureEvent::applyEffect(CityEntity& target) const
{
    // Two kinds of infrastructure can fail: a utility goes offline, or a
    // road section is damaged and closed.
    if (auto* road = dynamic_cast<Road*>(&target)) {
        road->recordDamage();
        return;
    }
    requireKind<UtilityFacility>(target, "utility facility or road").fail();
}

} // namespace dr
