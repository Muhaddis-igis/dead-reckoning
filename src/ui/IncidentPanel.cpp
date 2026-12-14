#include "ui/IncidentPanel.h"

#include "core/EmergencyVehicle.h"
#include "core/SimulationEngine.h"
#include "ui/Theme.h"

#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

namespace dr::ui {

namespace {
QLabel* title(const QString& text)
{
    auto* l = new QLabel(text.toUpper());
    l->setObjectName(QStringLiteral("panelTitle"));
    return l;
}

// Small round marker matching the map symbol of a unit.
QIcon unitIcon(const EmergencyVehicle& v)
{
    QPixmap pm(20, 20);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    const QColor fill = v.status() == VehicleStatus::Available ? theme::Panel
                      : v.status() == VehicleStatus::Dispatched ? theme::Info : theme::Accent;
    p.setPen(QPen(v.isAvailable() ? theme::Ok : fill.lighter(150), 2));
    p.setBrush(fill);
    p.drawEllipse(QRectF(2, 2, 16, 16));
    QFont f(QStringLiteral("Segoe UI"));
    f.setPixelSize(10);
    f.setBold(true);
    p.setFont(f);
    p.setPen(v.isAvailable() ? theme::Ok : theme::Window);
    p.drawText(QRectF(2, 2, 16, 16), Qt::AlignCenter, QString(v.markerLetter()));
    return QIcon(pm);
}

QIcon dotIcon(const QColor& c)
{
    QPixmap pm(14, 14);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(c);
    p.drawEllipse(QRectF(2, 2, 10, 10));
    return QIcon(pm);
}
} // namespace

IncidentPanel::IncidentPanel(const SimulationEngine& engine, QWidget* parent)
    : QFrame(parent), m_engine(engine)
{
    setObjectName(QStringLiteral("panel"));
    setMinimumWidth(270);
    setMaximumWidth(330);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(6);

    // --- new incident ---------------------------------------------------------
    layout->addWidget(title(tr("New incident")));
    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignLeft);
    m_typeBox = new QComboBox;
    m_typeBox->addItem(dotIcon(theme::eventColor(EventType::Fire)), toString(EventType::Fire),
                       int(EventType::Fire));
    m_typeBox->addItem(dotIcon(theme::eventColor(EventType::Accident)), toString(EventType::Accident),
                       int(EventType::Accident));
    m_typeBox->addItem(dotIcon(theme::eventColor(EventType::InfrastructureFailure)),
                       toString(EventType::InfrastructureFailure), int(EventType::InfrastructureFailure));
    m_severityBox = new QComboBox;
    m_severityBox->addItems({tr("Minor"), tr("Major"), tr("Critical")});
    m_severityBox->setCurrentIndex(1);
    form->addRow(tr("Type"), m_typeBox);
    form->addRow(tr("Severity"), m_severityBox);
    layout->addLayout(form);

    m_targetLabel = new QLabel;
    m_targetLabel->setObjectName(QStringLiteral("targetBox"));
    m_targetLabel->setWordWrap(true);
    m_targetHint = new QLabel;
    m_targetHint->setObjectName(QStringLiteral("muted"));
    m_targetHint->setWordWrap(true);
    m_initiateButton = new QPushButton(tr("Initiate incident"));
    m_initiateButton->setObjectName(QStringLiteral("primary"));
    layout->addWidget(m_targetLabel);
    layout->addWidget(m_targetHint);
    layout->addWidget(m_initiateButton);
    layout->addSpacing(8);

    // --- open incidents -------------------------------------------------------
    layout->addWidget(title(tr("Open incidents")));
    m_incidentList = new QListWidget;
    m_incidentList->setMinimumHeight(90);
    m_incidentList->setWordWrap(true);
    m_incidentList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_resolveButton = new QPushButton(tr("Resolve selected incident"));
    layout->addWidget(m_incidentList, 2);
    layout->addWidget(m_resolveButton);
    layout->addSpacing(8);

    // --- emergency units ------------------------------------------------------
    layout->addWidget(title(tr("Emergency units")));
    m_vehicleList = new QListWidget;
    m_vehicleList->setIconSize(QSize(20, 20));
    m_vehicleList->setWordWrap(true);
    m_vehicleList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_dispatchHint = new QLabel;
    m_dispatchHint->setObjectName(QStringLiteral("muted"));
    m_dispatchHint->setWordWrap(true);
    m_dispatchButton = new QPushButton(tr("Dispatch unit to incident"));
    m_dispatchButton->setObjectName(QStringLiteral("primary"));
    layout->addWidget(m_vehicleList, 3);
    layout->addWidget(m_dispatchHint);
    layout->addWidget(m_dispatchButton);

    // --- wiring (signals and slots) --------------------------------------------
    connect(m_typeBox, &QComboBox::currentIndexChanged, this, [this] {
        updateTargetBox();
        updateButtons();
    });
    connect(m_initiateButton, &QPushButton::clicked, this, [this] {
        emit initiateRequested(currentType(), m_targetId, m_severityBox->currentIndex() + 1);
    });
    connect(m_incidentList, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        if (const Incident* inc = m_engine.displayedCity().incident(item->data(Qt::UserRole).toString()))
            emit entityFocusRequested(inc->targetId());
    });
    connect(m_incidentList, &QListWidget::currentItemChanged, this, [this] {
        refreshVehicles(); // role tags depend on the chosen incident
        updateButtons();
    });
    connect(m_resolveButton, &QPushButton::clicked, this, [this] {
        if (!selectedIncidentId().isEmpty())
            emit resolveRequested(selectedIncidentId());
    });
    connect(m_vehicleList, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        emit entityFocusRequested(item->data(Qt::UserRole).toString());
    });
    connect(m_vehicleList, &QListWidget::currentItemChanged, this, [this] { updateButtons(); });
    connect(m_dispatchButton, &QPushButton::clicked, this, [this] {
        emit dispatchRequested(selectedVehicleId(), selectedIncidentId());
    });

    refresh();
}

EventType IncidentPanel::currentType() const
{
    return static_cast<EventType>(m_typeBox->currentData().toInt());
}

QString IncidentPanel::selectedIncidentId() const
{
    const QListWidgetItem* item = m_incidentList->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QString();
}

QString IncidentPanel::selectedVehicleId() const
{
    const QListWidgetItem* item = m_vehicleList->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QString();
}

void IncidentPanel::setSelectedEntity(const QString& id)
{
    m_targetId = id;
    updateTargetBox();
    updateButtons();
}

void IncidentPanel::setLiveMode(bool live)
{
    m_live = live;
    m_typeBox->setEnabled(live);
    m_severityBox->setEnabled(live);
    updateTargetBox();
    updateButtons();
}

void IncidentPanel::refresh()
{
    refreshIncidents();
    refreshVehicles();
    updateTargetBox();
    updateButtons();
}

void IncidentPanel::updateTargetBox()
{
    const CityEntity* e = m_engine.displayedCity().find(m_targetId);
    if (!e) {
        m_targetLabel->setText(tr("<span style='color:#8b98ad'>Target:</span> click a building or road on the map"));
        m_targetHint->setText(tr("Fire: any building. Accident: a road. Failure: a utility (PWR / H2O / TEL)."));
        return;
    }
    m_targetLabel->setText(tr("<span style='color:#8b98ad'>Target:</span> <b>%1</b> (%2)<br>%3")
                               .arg(e->name(), e->id(), e->typeLabel()));
    if (!m_live)
        m_targetHint->setText(tr("Historical view: return to the latest state to start incidents."));
    else if (e->acceptsIncident(currentType())) // the entity decides (virtual call)
        m_targetHint->setText(tr("<span style='color:#22c55e'>Valid target for %1.</span>")
                                  .arg(toString(currentType()).toLower()));
    else
        m_targetHint->setText(tr("<span style='color:#ef4444'>Not a valid %1 target in its current state.</span>")
                                  .arg(toString(currentType()).toLower()));
}

void IncidentPanel::updateButtons()
{
    const City& city = m_engine.displayedCity();
    const CityEntity* target = city.find(m_targetId);
    m_initiateButton->setEnabled(m_live && target && target->acceptsIncident(currentType()));

    const Incident* inc = city.incident(selectedIncidentId());
    m_resolveButton->setEnabled(m_live && inc && inc->isOpen());

    const auto* unit = city.findAs<EmergencyVehicle>(selectedVehicleId());
    QString hint;
    bool canDispatch = m_live && inc && unit;
    if (!m_live)
        hint = tr("Read-only while viewing history.");
    else if (!inc)
        hint = tr("Select an open incident, then a unit.");
    else if (!unit)
        hint = tr("Select a unit for %1.").arg(inc->id());
    else if (!unit->isAvailable()) {
        hint = tr("%1 is busy (%2).").arg(unit->name(), toString(unit->status()).toLower());
        canDispatch = false;
    } else if (!unit->canRespondTo(inc->type())) {
        hint = tr("A %1 cannot respond to a %2.").arg(unit->typeLabel(), toString(inc->type()).toLower());
        canDispatch = false;
    } else {
        hint = tr("%1 will respond as %2 unit.")
                   .arg(unit->name(), toString(unit->roleFor(inc->type())).toLower());
    }
    m_dispatchHint->setText(hint);
    m_dispatchButton->setEnabled(canDispatch);
}

void IncidentPanel::refreshIncidents()
{
    const QString keep = selectedIncidentId();
    const QSignalBlocker blocker(m_incidentList);
    m_incidentList->clear();
    const City& city = m_engine.displayedCity();
    for (const Incident& inc : city.incidents()) {
        if (!inc.isOpen())
            continue;
        const CityEntity* target = city.find(inc.targetId());
        auto* item = new QListWidgetItem(
            dotIcon(theme::eventColor(inc.type())),
            tr("%1  %2 (%3)\n%4  -  %5, %6 unit(s)")
                .arg(inc.id(), toString(inc.type()), inc.severityLabel(),
                     target ? target->name() : inc.targetId(), toString(inc.status()))
                .arg(inc.responders().size()));
        item->setData(Qt::UserRole, inc.id());
        m_incidentList->addItem(item);
        if (inc.id() == keep)
            m_incidentList->setCurrentItem(item);
    }
    if (m_incidentList->count() == 0) {
        auto* item = new QListWidgetItem(tr("No open incidents"));
        item->setFlags(Qt::NoItemFlags);
        m_incidentList->addItem(item);
    }
}

void IncidentPanel::refreshVehicles()
{
    const QString keep = selectedVehicleId();
    const QSignalBlocker blocker(m_vehicleList);
    m_vehicleList->clear();
    const City& city = m_engine.displayedCity();
    const Incident* inc = city.incident(selectedIncidentId());
    for (const EmergencyVehicle* v : city.all<EmergencyVehicle>()) {
        QString line2;
        switch (v->status()) {
        case VehicleStatus::Available:  line2 = tr("Available at base"); break;
        case VehicleStatus::Dispatched:
            line2 = tr("En route to %1, ETA %2").arg(v->assignedIncident(), v->eta().toString());
            break;
        case VehicleStatus::OnScene:    line2 = tr("On scene at %1").arg(v->assignedIncident()); break;
        }
        QString tag;
        if (inc && v->isAvailable() && v->canRespondTo(inc->type()))
            tag = v->roleFor(inc->type()) == ResponseRole::Primary ? tr("   [primary]") : tr("   [support]");
        auto* item = new QListWidgetItem(unitIcon(*v),
                                         tr("%1 - %2%3\n%4").arg(v->name(), v->typeLabel(), tag, line2));
        item->setData(Qt::UserRole, v->id());
        if (inc && !(v->isAvailable() && v->canRespondTo(inc->type())))
            item->setForeground(theme::Muted);
        m_vehicleList->addItem(item);
        if (v->id() == keep)
            m_vehicleList->setCurrentItem(item);
    }
}

} // namespace dr::ui
