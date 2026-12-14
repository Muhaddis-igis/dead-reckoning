#pragma once
// Bottom panel: clock, live/historical indicator, chronological event table
// and the timeline controls used to reconstruct earlier states.

#include <QFrame>

class QLabel;
class QPushButton;
class QSlider;
class QTableWidget;

namespace dr {
class SimulationEngine;
}

namespace dr::ui {

class EventHistoryPanel : public QFrame {
    Q_OBJECT
public:
    explicit EventHistoryPanel(const SimulationEngine& engine, QWidget* parent = nullptr);

    bool isClockRunning() const { return m_running; }

public slots:
    void appendEvent(int index);
    void rebuild();
    void setViewMode(bool historical, int index);
    void updateClock();
    void setClockRunning(bool running);

signals:
    void reconstructRequested(int eventIndex);
    void returnToLatestRequested();
    void clockRunningChanged(bool running);

private:
    void addRow(int index);
    void updateTimelineLabel();
    void restyleRows();

    const SimulationEngine& m_engine;
    bool m_running = true;

    QLabel* m_clock = nullptr;
    QLabel* m_mode = nullptr;
    QPushButton* m_runButton = nullptr;
    QTableWidget* m_table = nullptr;
    QSlider* m_slider = nullptr;
    QLabel* m_timelineLabel = nullptr;
    QPushButton* m_reconstructButton = nullptr;
    QPushButton* m_latestButton = nullptr;
};

} // namespace dr::ui
