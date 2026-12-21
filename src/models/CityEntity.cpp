#include "models/CityEntity.h"

#include "models/Building.h"
#include "models/EmergencyVehicle.h"
#include "models/Exceptions.h"
#include "models/Road.h"
#include "models/UtilityFacility.h"

namespace dr {

int CityEntity::s_liveCount = 0;

// [CS-212: Constructors and destructors] constructor with member initialiser list; rejects an empty ID
CityEntity::CityEntity(QString id, QString name, Point2D position)
    : m_id(std::move(id)), m_name(std::move(name)), m_position(position)
{
    if (m_id.isEmpty())
        throw InvalidTargetError(QStringLiteral("A city entity needs a non-empty ID"));
    ++s_liveCount;
}

CityEntity::CityEntity(const CityEntity& other)
    : m_id(other.m_id), m_name(other.m_name), m_position(other.m_position), m_source(other.m_source)
{
    ++s_liveCount;
}

CityEntity& CityEntity::operator=(const CityEntity& other)
{
    // [CS-212: const, this and static] `this` guards against self-assignment
    if (this != &other) { // self-assignment guard using `this`
        m_id = other.m_id;
        m_name = other.m_name;
        m_position = other.m_position;
        m_source = other.m_source;
    }
    return *this;
}

// [CS-212: Constructors and destructors] destructor keeps the live-object count correct
CityEntity::~CityEntity()
{
    --s_liveCount;
}

bool CityEntity::acceptsIncident(EventType) const
{
    return false;
}

void CityEntity::resolveIncident(EventType) {}

QJsonObject CityEntity::toJson() const
{
    QJsonObject o;
    o[QStringLiteral("kind")] = toString(kind());
    o[QStringLiteral("id")] = m_id;
    o[QStringLiteral("name")] = m_name;
    o[QStringLiteral("x")] = m_position.x();
    o[QStringLiteral("y")] = m_position.y();
    if (!m_source.isEmpty())
        o[QStringLiteral("source")] = m_source;
    return o;
}

std::unique_ptr<CityEntity> CityEntity::fromJson(const QJsonObject& obj)
{
    std::unique_ptr<CityEntity> e = create(obj);
    e->m_source = obj.value(QStringLiteral("source")).toString();
    return e;
}

std::unique_ptr<CityEntity> CityEntity::create(const QJsonObject& obj)
{
    const QString cls = obj.value(QStringLiteral("class")).toString();
    if (cls == QLatin1String("Building"))
        return Building::fromJson(obj);
    if (cls == QLatin1String("UtilityFacility"))
        return UtilityFacility::fromJson(obj);
    if (cls == QLatin1String("Road"))
        return Road::fromJson(obj);
    if (cls == QLatin1String("FireTruck") || cls == QLatin1String("Ambulance")
        || cls == QLatin1String("RepairCrew"))
        return EmergencyVehicle::fromJson(obj);
    throw PersistenceError(QStringLiteral("Unknown entity class '%1'").arg(cls));
}

} // namespace dr
