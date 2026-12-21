#include "models/City.h"

#include "models/Building.h"
#include "models/Exceptions.h"
#include "models/Road.h"
#include "models/Vehicle.h"

#include <QJsonArray>

namespace dr {

City::City(QString name) : m_name(std::move(name)) {}

// [CS-212: Constructors and destructors] deep-copy constructor
City::City(const City& other)
    : m_name(other.m_name), m_bounds(other.m_bounds), m_frame(other.m_frame), m_incidents(other.m_incidents)
{
    m_entities.reserve(other.m_entities.size());
    for (const auto& e : other.m_entities)
        // [CS-212: Pointers] copying through a base-class pointer
        m_entities.push_back(e->clone()); // virtual constructor keeps the real type
}

City& City::operator=(const City& other)
{
    if (this != &other) {
        City copy(other);
        swap(*this, copy);
    }
    return *this;
}

CityEntity& City::addEntity(std::unique_ptr<CityEntity> entity)
{
    if (!entity)
        throw InvalidTargetError(QStringLiteral("Cannot add an empty entity"));
    if (find(entity->id()))
        throw InvalidTargetError(QStringLiteral("Duplicate entity ID '%1'").arg(entity->id()));
    m_entities.push_back(std::move(entity));
    return *m_entities.back();
}

CityEntity* City::find(const QString& id)
{
    // Reuse the const version instead of duplicating the search.
    return const_cast<CityEntity*>(static_cast<const City*>(this)->find(id));
}

const CityEntity* City::find(const QString& id) const
{
    for (const auto& e : m_entities)
        if (e->id() == id)
            return e.get();
    return nullptr;
}

const CityEntity* City::find(const Point2D& p) const
{
    // Vehicles are drawn on top, then buildings, then roads: pick in that order.
    for (EntityKind k : {EntityKind::Vehicle, EntityKind::Building, EntityKind::Road})
        for (const auto& e : m_entities)
            if (e->kind() == k && e->contains(p))
                return e.get();
    return nullptr;
}

CityEntity& City::operator[](const QString& id)
{
    if (CityEntity* e = find(id))
        return *e;
    throw InvalidTargetError(QStringLiteral("No entity with ID '%1'").arg(id));
}

const CityEntity& City::operator[](const QString& id) const
{
    if (const CityEntity* e = find(id))
        return *e;
    throw InvalidTargetError(QStringLiteral("No entity with ID '%1'").arg(id));
}

void City::addIncident(const Incident& incident)
{
    if (this->incident(incident.id()))
        throw InvalidOperationError(QStringLiteral("Duplicate incident ID '%1'").arg(incident.id()));
    m_incidents.push_back(incident);
}

Incident* City::incident(const QString& id)
{
    for (auto& i : m_incidents)
        if (i.id() == id)
            return &i;
    return nullptr;
}

const Incident* City::incident(const QString& id) const
{
    for (const auto& i : m_incidents)
        if (i.id() == id)
            return &i;
    return nullptr;
}

const Incident* City::openIncidentOn(const QString& entityId) const
{
    for (const auto& i : m_incidents)
        if (i.isOpen() && i.targetId() == entityId)
            return &i;
    return nullptr;
}

int City::openIncidentCount() const
{
    int n = 0;
    for (const auto& i : m_incidents)
        n += i.isOpen() ? 1 : 0;
    return n;
}

QJsonObject City::toJson() const
{
    QJsonArray entities;
    for (const auto& e : m_entities)
        entities.append(e->toJson()); // polymorphic serialisation
    QJsonArray incidents;
    for (const auto& i : m_incidents)
        incidents.append(i.toJson());

    QJsonObject o;
    o[QStringLiteral("name")] = m_name;
    o[QStringLiteral("bounds")] = QJsonArray{m_bounds.x(), m_bounds.y(), m_bounds.width(), m_bounds.height()};
    if (m_frame.isValid())
        o[QStringLiteral("frame")] = m_frame.toJson();
    o[QStringLiteral("entities")] = entities;
    o[QStringLiteral("incidents")] = incidents;
    return o;
}

City City::fromJson(const QJsonObject& o)
{
    if (!o.value(QStringLiteral("entities")).isArray())
        throw PersistenceError(QStringLiteral("City data has no 'entities' array"));
    City city(o.value(QStringLiteral("name")).toString(QStringLiteral("Loaded City")));
    const QJsonArray b = o.value(QStringLiteral("bounds")).toArray();
    if (b.size() == 4)
        city.m_bounds = Rect2D(b.at(0).toDouble(), b.at(1).toDouble(), b.at(2).toDouble(), b.at(3).toDouble());
    city.m_frame = LocalFrame::fromJson(o.value(QStringLiteral("frame")).toObject());
    for (const auto& v : o.value(QStringLiteral("entities")).toArray())
        city.addEntity(CityEntity::fromJson(v.toObject()));
    for (const auto& v : o.value(QStringLiteral("incidents")).toArray())
        city.addIncident(Incident::fromJson(v.toObject()));
    return city;
}

} // namespace dr
