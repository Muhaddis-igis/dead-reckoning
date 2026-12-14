#pragma once
// Central top-down city canvas (custom QPainter widget). Reads the city the
// engine currently displays (live or reconstructed) through a const
// reference, so the view cannot change the simulation.

#include <QTimer>
#include <QTransform>
#include <QWidget>

namespace dr {
class Building;
class City;
class EmergencyVehicle;
class Road;
class SimulationEngine;
} // namespace dr

namespace dr::ui {

class CityView : public QWidget {
    Q_OBJECT
public:
    explicit CityView(const SimulationEngine& engine, QWidget* parent = nullptr);

    QString selectedId() const { return m_selectedId; }
    QSize sizeHint() const override { return {900, 560}; }

public slots:
    void setSelectedId(const QString& id);

signals:
    void entitySelected(const QString& id); // empty string = nothing selected

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void updateTransform();
    QString entityAt(const QPointF& screenPos) const;

    void drawGround(QPainter& p, const City& city) const;
    void drawRoad(QPainter& p, const Road& road) const;
    void drawBuilding(QPainter& p, const Building& b) const;
    void drawIncidents(QPainter& p, const City& city) const;
    void drawVehicle(QPainter& p, const EmergencyVehicle& v) const;
    void drawHighlight(QPainter& p, const City& city, const QString& id, const QColor& color) const;
    void drawLegend(QPainter& p) const;
    void drawHistoricalOverlay(QPainter& p) const;

    const SimulationEngine& m_engine;
    QString m_selectedId;
    QString m_hoverId;
    QTransform m_toScreen;
    QTransform m_toWorld;
    QTimer m_pulse;     // drives the incident marker animation
    double m_phase = 0; // 0..1
};

} // namespace dr::ui
