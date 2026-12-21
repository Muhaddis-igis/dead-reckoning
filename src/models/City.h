#pragma once
// The simulated city: owns all entities (composition through unique_ptr) and
// the incident records. Copying a City makes a deep, independent copy, which
// is what the historical reconstruction relies on.

#include "models/CityEntity.h"
#include "models/Incident.h"
#include "models/LocalFrame.h"

#include <memory>
#include <vector>

// [CS-212: Namespaces] all project code is in namespace dr
namespace dr {

class City {
public:
    // Size of the built-in city. Its centre is also the scene origin of the
    // 3D view; imported maps are placed so their reference point lands there.
    static constexpr double WorldWidth = 1400.0;
    static constexpr double WorldHeight = 860.0;

    explicit City(QString name = QStringLiteral("Unnamed City"));
    City(const City& other);            // deep copy via virtual clone()
    City& operator=(const City& other); // copy-and-swap
    // [CS-212: Advanced topics] move semantics
    City(City&&) noexcept = default;
    City& operator=(City&&) noexcept = default;
    ~City() = default;

    const QString& name() const { return m_name; }

    // Area covered by the city in world units (the built-in grid, or the
    // extent of an imported map).
    const Rect2D& bounds() const { return m_bounds; }
    void setBounds(const Rect2D& r) { m_bounds = r; }
    // Map coordinate system of an imported city (invalid for the built-in one).
    const LocalFrame& frame() const { return m_frame; }
    void setFrame(const LocalFrame& f) { m_frame = f; }
    bool isImported() const { return m_frame.isValid(); }

    CityEntity& addEntity(std::unique_ptr<CityEntity> entity); // throws on duplicate ID

    // Overloaded lookups: by ID, or by a map position (hit test).
    // [CS-212: Pointers] non-owning (observer) pointer, nullptr when the ID is unknown
    CityEntity* find(const QString& id);
    const CityEntity* find(const QString& id) const;
    // [CS-212: Function overloading and overriding] find by ID or by map position
    const CityEntity* find(const Point2D& worldPos) const;

    // Throwing lookup: InvalidTargetError if the ID does not exist.
    // [CS-212: Operator overloading] subscript operator: lookup by ID that throws when the ID is unknown
    CityEntity& operator[](const QString& id);
    const CityEntity& operator[](const QString& id) const;

    // [CS-212: Templates and container classes] member function templates findAs<T>() and all<T>()
    // Member function templates: typed access without exposing the storage.
    template <typename T>
    // [CS-212: Pointers] dynamic_cast: checked down-cast from a base-class pointer
    T* findAs(const QString& id) { return dynamic_cast<T*>(find(id)); }
    template <typename T>
    const T* findAs(const QString& id) const { return dynamic_cast<const T*>(find(id)); }
    template <typename T>
    std::vector<const T*> all() const
    {
        std::vector<const T*> out;
        for (const auto& e : m_entities)
            if (auto p = dynamic_cast<const T*>(e.get()))
                out.push_back(p);
        return out;
    }

    const std::vector<std::unique_ptr<CityEntity>>& entities() const { return m_entities; }
    std::size_t entityCount() const { return m_entities.size(); }

    // --- incidents ---------------------------------------------------------
    void addIncident(const Incident& incident);
    Incident* incident(const QString& id);
    const Incident* incident(const QString& id) const;
    const std::vector<Incident>& incidents() const { return m_incidents; }
    const Incident* openIncidentOn(const QString& entityId) const;
    int openIncidentCount() const;

    // --- persistence helpers -------------------------------------------------
    QJsonObject toJson() const;
    static City fromJson(const QJsonObject& obj); // throws PersistenceError

    // The predefined scenario city used for "New Scenario".
    static City createDefault();

    // [CS-212: Friend functions and friend classes] friend swap() used by copy-and-swap assignment
    friend void swap(City& a, City& b) noexcept
    {
        using std::swap;
        swap(a.m_name, b.m_name);
        swap(a.m_bounds, b.m_bounds);
        swap(a.m_frame, b.m_frame);
        swap(a.m_entities, b.m_entities);
        swap(a.m_incidents, b.m_incidents);
    }

private:
    QString m_name;
    Rect2D m_bounds{0.0, 0.0, WorldWidth, WorldHeight};
    LocalFrame m_frame;
    // [CS-212: Pointers] owning smart pointers: the City deletes its entities
    std::vector<std::unique_ptr<CityEntity>> m_entities;
    // [CS-212: Composition] composition: incidents and entities live and die with their City
    std::vector<Incident> m_incidents;
};

} // namespace dr
