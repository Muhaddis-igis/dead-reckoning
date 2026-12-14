#include "core/IncidentEvents.h"

#include "core/Building.h"
#include "core/Exceptions.h"
#include "core/Road.h"
#include "core/UtilityFacility.h"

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
    requireKind<UtilityFacility>(target, "utility facility").fail();
}

} // namespace dr
