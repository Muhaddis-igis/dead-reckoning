#pragma once
// Right panel: details of the selected entity plus a short city overview.
// Refreshed whenever the displayed city changes, so it always matches the map
// (including reconstructed historical states).

#include <QFrame>

class QFormLayout;
class QLabel;

namespace dr {
class Building;
class EmergencyVehicle;
class Road;
class SimulationEngine;
} // namespace dr

namespace dr::ui {

class EntityInfoPanel : public QFrame {
    Q_OBJECT
public:
    explicit EntityInfoPanel(const SimulationEngine& engine, QWidget* parent = nullptr);

public slots:
    void showEntity(const QString& id);
    void refresh();

private:
    void addRow(const QString& label, const QString& value, const QString& color = {});
    void describeBuilding(const Building& b);
    void describeRoad(const Road& r);
    void describeVehicle(const EmergencyVehicle& v);
    void describeIncidentOn(const QString& entityId);
    void refreshOverview();

    const SimulationEngine& m_engine;
    QString m_id;
    QLabel* m_header = nullptr;
    QLabel* m_subHeader = nullptr;
    QFormLayout* m_form = nullptr;
    QFormLayout* m_overview = nullptr;
};

} // namespace dr::ui
