#pragma once
// Adapter between the domain model and QML: turns entities, incidents and
// log entries into plain QVariantMaps (rows of MapListModel) and builds the
// detail rows for the selected-entity panel. QML never sees domain classes,
// and the domain classes know nothing about QML.
//
// 3D convention: the 2D city plane (x, y) maps to the 3D ground plane (x, z),
// centred on the origin; y is up. One world unit = one scene unit.

#include <QVariantMap>

namespace dr {
class Building;
class City;
class CityEntity;
class EmergencyVehicle;
class Incident;
class Road;
struct LogEntry;
} // namespace dr

namespace dr::ui {

class EntityPresenter {
public:
    static double sceneX(double worldX);
    static double sceneZ(double worldY);
    static double buildingHeight(const Building& b);

    static QVariantMap buildingRow(const Building& b, const City& city);
    static QVariantMap roadRow(const Road& r, const City& city);
    static QVariantMap vehicleRow(const EmergencyVehicle& v, double minutes);
    static QVariantMap incidentRow(const Incident& i, const City& city);
    static QVariantMap eventRow(const LogEntry& e, int index, const City& city);

    // {title, subtitle, kind, rows:[{label, value, tone}]}; empty map if id unknown.
    static QVariantMap details(const QString& id, const City& city, double minutes);

private:
    static void addRow(QVariantList& rows, const QString& label, const QString& value,
                       const QString& tone = QString());
    static void addIncidentRows(QVariantList& rows, const QString& entityId, const City& city);
};

} // namespace dr::ui
