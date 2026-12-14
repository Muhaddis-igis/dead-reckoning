#include "ui/EventHistoryPanel.h"

#include "core/SimulationEngine.h"
#include "ui/Theme.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QStyle>
#include <QTableWidget>
#include <algorithm>
#include <QVBoxLayout>

namespace dr::ui {

EventHistoryPanel::EventHistoryPanel(const SimulationEngine& engine, QWidget* parent)
    : QFrame(parent), m_engine(engine)
{
    setObjectName(QStringLiteral("panel"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(6);

    // --- header: title, clock, mode, run/pause ----------------------------------
    auto* header = new QHBoxLayout;
    auto* title = new QLabel(tr("EVENT HISTORY & TIMELINE"));
    title->setObjectName(QStringLiteral("panelTitle"));
    m_mode = new QLabel;
    m_clock = new QLabel;
    m_runButton = new QPushButton;
    m_runButton->setToolTip(tr("Run or pause the simulation clock (1 simulated minute per second)"));
    header->addWidget(title);
    header->addStretch(1);
    header->addWidget(m_mode);
    header->addSpacing(10);
    header->addWidget(m_clock);
    header->addSpacing(10);
    header->addWidget(m_runButton);
    layout->addLayout(header);

    // --- table ---------------------------------------------------------------------
    m_table = new QTableWidget(0, 5);
    m_table->setHorizontalHeaderLabels({tr("#"), tr("Time"), tr("Event"), tr("Affected entity"), tr("Description")});
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setAlternatingRowColors(true);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_table->setColumnWidth(0, 40);
    m_table->setColumnWidth(1, 60);
    m_table->setColumnWidth(2, 170);
    m_table->setColumnWidth(3, 200);
    m_table->verticalHeader()->setDefaultSectionSize(24);
    layout->addWidget(m_table, 1);

    // --- timeline controls -------------------------------------------------------
    auto* timeline = new QHBoxLayout;
    auto* tlTitle = new QLabel(tr("Reconstruct at:"));
    tlTitle->setObjectName(QStringLiteral("muted"));
    m_slider = new QSlider(Qt::Horizontal);
    m_slider->setRange(0, 0);
    m_slider->setPageStep(1);
    m_timelineLabel = new QLabel;
    m_timelineLabel->setMinimumWidth(220);
    m_reconstructButton = new QPushButton(tr("Reconstruct state"));
    m_reconstructButton->setObjectName(QStringLiteral("primary"));
    m_latestButton = new QPushButton(tr("Return to latest"));
    timeline->addWidget(tlTitle);
    timeline->addWidget(m_slider, 1);
    timeline->addWidget(m_timelineLabel);
    timeline->addWidget(m_reconstructButton);
    timeline->addWidget(m_latestButton);
    layout->addLayout(timeline);

    // --- wiring ------------------------------------------------------------------------
    connect(m_runButton, &QPushButton::clicked, this, [this] {
        setClockRunning(!m_running);
        emit clockRunningChanged(m_running);
    });
    connect(m_slider, &QSlider::valueChanged, this, [this](int v) {
        if (v >= 0 && v < m_table->rowCount()) {
            const QSignalBlocker b(m_table);
            m_table->selectRow(v);
        }
        updateTimelineLabel();
    });
    connect(m_table, &QTableWidget::itemSelectionChanged, this, [this] {
        const int row = m_table->currentRow();
        if (row >= 0)
            m_slider->setValue(row);
    });
    connect(m_table, &QTableWidget::cellDoubleClicked, this,
            [this](int row, int) { emit reconstructRequested(row); });
    connect(m_reconstructButton, &QPushButton::clicked, this, [this] {
        if (m_table->rowCount() > 0)
            emit reconstructRequested(m_slider->value());
    });
    connect(m_latestButton, &QPushButton::clicked, this, &EventHistoryPanel::returnToLatestRequested);

    setClockRunning(true);
    rebuild();
}

void EventHistoryPanel::setClockRunning(bool running)
{
    m_running = running;
    m_runButton->setText(running ? tr("Pause clock") : tr("Run clock"));
}

void EventHistoryPanel::rebuild()
{
    m_table->setRowCount(0);
    for (int i = 0; i < int(m_engine.log().size()); ++i)
        addRow(i);
    m_slider->setRange(0, std::max(0, m_table->rowCount() - 1));
    m_slider->setValue(m_slider->maximum());
    setViewMode(m_engine.isHistorical(), m_engine.historicalIndex());
}

void EventHistoryPanel::appendEvent(int index)
{
    addRow(index);
    const bool followLatest = !m_engine.isHistorical();
    m_slider->setRange(0, m_table->rowCount() - 1);
    if (followLatest) {
        m_slider->setValue(m_slider->maximum());
        m_table->scrollToBottom();
    }
    restyleRows();
    updateTimelineLabel();
}

void EventHistoryPanel::addRow(int index)
{
    const LogEntry& entry = m_engine.log().entry(std::size_t(index));
    const Event& ev = *entry.event;
    const CityEntity* target = m_engine.currentCity().find(ev.targetId());

    const int row = m_table->rowCount();
    m_table->insertRow(row);
    auto* num = new QTableWidgetItem(QString::number(ev.sequence()));
    auto* time = new QTableWidgetItem(ev.time().toString());
    auto* type = new QTableWidgetItem(toString(ev.type()));
    type->setForeground(theme::eventColor(ev.type()));
    QFont bold = type->font();
    bold.setBold(true);
    type->setFont(bold);
    auto* who = new QTableWidgetItem(target ? QStringLiteral("%1 (%2)").arg(target->name(), target->id())
                                            : ev.targetId());
    auto* desc = new QTableWidgetItem(entry.description);
    desc->setToolTip(entry.description);
    m_table->setItem(row, 0, num);
    m_table->setItem(row, 1, time);
    m_table->setItem(row, 2, type);
    m_table->setItem(row, 3, who);
    m_table->setItem(row, 4, desc);
}

void EventHistoryPanel::setViewMode(bool historical, int index)
{
    if (historical) {
        m_mode->setObjectName(QStringLiteral("modeHistoric"));
        m_mode->setText(tr("HISTORICAL  #%1").arg(index + 1));
        m_clock->setObjectName(QStringLiteral("clockHistoric"));
        m_latestButton->setObjectName(QStringLiteral("historic"));
        const QSignalBlocker b(m_slider);
        m_slider->setValue(index);
        m_table->selectRow(index);
    } else {
        m_mode->setObjectName(QStringLiteral("modeLive"));
        m_mode->setText(tr("LIVE"));
        m_clock->setObjectName(QStringLiteral("clock"));
        m_latestButton->setObjectName(QString());
    }
    // Re-polish so the object-name based style sheet rules are re-applied.
    for (QWidget* w : {static_cast<QWidget*>(m_mode), static_cast<QWidget*>(m_clock),
                       static_cast<QWidget*>(m_latestButton)}) {
        w->style()->unpolish(w);
        w->style()->polish(w);
    }
    m_latestButton->setEnabled(historical);
    restyleRows();
    updateClock();
    updateTimelineLabel();
}

void EventHistoryPanel::updateClock()
{
    if (m_engine.isHistorical())
        m_clock->setText(m_engine.displayedTime().toString());
    else
        m_clock->setText(m_engine.clock().toString());
    m_clock->setToolTip(tr("Live clock: %1").arg(m_engine.clock().toLongString()));
}

void EventHistoryPanel::restyleRows()
{
    // In historical view, events after the reconstruction point are dimmed:
    // they are still in the history, just not applied to the displayed city.
    const bool historical = m_engine.isHistorical();
    const int cut = m_engine.historicalIndex();
    for (int r = 0; r < m_table->rowCount(); ++r) {
        const bool future = historical && r > cut;
        for (int c = 0; c < m_table->columnCount(); ++c) {
            QTableWidgetItem* item = m_table->item(r, c);
            if (!item)
                continue;
            if (c == 2)
                item->setForeground(future ? theme::Muted.darker(130)
                                           : theme::eventColor(m_engine.log().event(std::size_t(r)).type()));
            else
                item->setForeground(future ? theme::Muted.darker(130) : theme::Text);
            item->setBackground(historical && r == cut ? QColor(0x7c, 0x2d, 0x12) : QBrush());
        }
    }
}

void EventHistoryPanel::updateTimelineLabel()
{
    const int n = m_table->rowCount();
    m_reconstructButton->setEnabled(n > 0);
    m_slider->setEnabled(n > 0);
    if (n == 0) {
        m_timelineLabel->setText(tr("<span style='color:#8b98ad'>No events recorded yet</span>"));
        return;
    }
    const int v = m_slider->value();
    const Event& ev = m_engine.log().event(std::size_t(v));
    m_timelineLabel->setText(tr("after event <b>#%1</b> of %2  (%3, %4)")
                                 .arg(v + 1)
                                 .arg(n)
                                 .arg(ev.time().toString(), toString(ev.type())));
}

} // namespace dr::ui
