#pragma once
// Left panel: start incidents, see open incidents, dispatch and resolve.
// It only *requests* actions through signals; MainWindow forwards them to the
// SimulationEngine, which applies the rules.

#include "core/Types.h"

#include <QFrame>

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;

namespace dr {
class SimulationEngine;
}

namespace dr::ui {

class IncidentPanel : public QFrame {
    Q_OBJECT
public:
    explicit IncidentPanel(const SimulationEngine& engine, QWidget* parent = nullptr);

    QString selectedIncidentId() const;
    QString selectedVehicleId() const;

public slots:
    void refresh();
    void setSelectedEntity(const QString& id);
    void setLiveMode(bool live);

signals:
    void initiateRequested(dr::EventType type, const QString& targetId, int severity);
    void dispatchRequested(const QString& vehicleId, const QString& incidentId);
    void resolveRequested(const QString& incidentId);
    void entityFocusRequested(const QString& entityId);

private:
    EventType currentType() const;
    void updateTargetBox();
    void updateButtons();
    void refreshIncidents();
    void refreshVehicles();

    const SimulationEngine& m_engine;
    QString m_targetId;
    bool m_live = true;

    QComboBox* m_typeBox = nullptr;
    QComboBox* m_severityBox = nullptr;
    QLabel* m_targetLabel = nullptr;
    QLabel* m_targetHint = nullptr;
    QPushButton* m_initiateButton = nullptr;
    QListWidget* m_incidentList = nullptr;
    QPushButton* m_resolveButton = nullptr;
    QListWidget* m_vehicleList = nullptr;
    QPushButton* m_dispatchButton = nullptr;
    QLabel* m_dispatchHint = nullptr;
};

} // namespace dr::ui
