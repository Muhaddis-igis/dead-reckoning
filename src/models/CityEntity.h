#pragma once
// Abstract base class of everything that exists in the simulated city.
//  - Abstraction: pure virtual interface (kind, typeLabel, clone, ...).
//  - Encapsulation: identity and position are private; only derived classes
//    may move an entity (protected setter).
//  - Static member: a live-object counter updated by constructors/destructor.

#include "models/Geometry.h"
#include "models/Types.h"

#include <QJsonObject>
#include <QString>
#include <memory>

namespace dr {

class CityEntity {
public:
    // [CS-212: Constructors and destructors] virtual destructor: deleting through a base pointer destroys the whole object
    virtual ~CityEntity();

    // [CS-212: const, this and static] const member functions return const references
    const QString& id() const { return m_id; }
    const QString& name() const { return m_name; }
    Point2D position() const { return m_position; }

    // Where an imported entity came from, e.g. "amenity=hospital (feature 12)".
    // Empty for the built-in city.
    const QString& sourceInfo() const { return m_source; }
    void setSourceInfo(QString info) { m_source = std::move(info); }

    // --- interface every concrete entity must provide -------------------
    // [CS-212: Polymorphism and abstract classes] pure virtual functions make CityEntity an abstract class
    virtual EntityKind kind() const = 0;
    virtual QString typeLabel() const = 0;        // e.g. "Hospital", "Fire Truck"
    virtual Condition condition() const = 0;
    virtual QString statusSummary() const = 0;    // one line for lists/tooltips
    virtual bool contains(const Point2D& p) const = 0; // hit-testing for selection
    virtual std::unique_ptr<CityEntity> clone() const = 0; // deep copy (virtual constructor)

    // Can an incident of type t be started on this entity? Default: no.
    virtual bool acceptsIncident(EventType t) const;
    // Recovery when an incident of type t on this entity is resolved. Default: nothing.
    virtual void resolveIncident(EventType t);

    // Serialisation: base writes common fields, derived classes extend.
    virtual QJsonObject toJson() const;
    // Factory: rebuilds the correct derived class from JSON (throws PersistenceError).
    static std::unique_ptr<CityEntity> fromJson(const QJsonObject& obj);

    // [CS-212: const, this and static] static member function and static data member
    static int liveCount() { return s_liveCount; }

protected:
    // [CS-212: Constructors and destructors] protected constructors: only derived classes build a CityEntity
    CityEntity(QString id, QString name, Point2D position);
    CityEntity(const CityEntity& other);
    CityEntity& operator=(const CityEntity& other);

    void setPosition(const Point2D& p) { m_position = p; }

private:
    static std::unique_ptr<CityEntity> create(const QJsonObject& obj); // picks the derived class

    QString m_id;
    QString m_name;
    Point2D m_position;
    QString m_source;

    static int s_liveCount;
};

} // namespace dr
