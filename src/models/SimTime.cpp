#include "models/SimTime.h"

namespace dr {

const SimTime SimTime::ScenarioStart{8, 0};

QString SimTime::toString() const
{
    return QStringLiteral("%1:%2")
        .arg(hour(), 2, 10, QLatin1Char('0'))
        .arg(minute(), 2, 10, QLatin1Char('0'));
}

QString SimTime::toLongString() const
{
    return QStringLiteral("Day %1, %2").arg(day()).arg(toString());
}

} // namespace dr
