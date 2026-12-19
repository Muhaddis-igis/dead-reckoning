#pragma once
// The simulated city: owns all entities (composition through unique_ptr) and
// the incident records. Copying a City makes a deep, independent copy, which
// is what the historical reconstruction relies on.

#include "models/CityEntity.h"
#include "models/Incident.h"
#include "models/LocalFrame.h"

#include <memory>
#include <vector>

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
    CityEntity* find(const QString& id);
    const CityEntity* find(const QString& id) const;
    const CityEntity* find(const Point2D& worldPos) const;

    // Throwing lookup: InvalidTargetError if the ID does not exist.
    CityEntity& operator[](const QString& id);
    const CityEntity& operator[](const QString& id) const;

    // Member function templates: typed access without exposing the storage.
    template <typename T>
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
    std::vector<std::unique_ptr<CityEntity>> m_entities;
    std::vector<Incident> m_incidents;
};

} // namespace dr
