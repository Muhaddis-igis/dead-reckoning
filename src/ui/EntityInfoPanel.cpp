#include "ui/EntityInfoPanel.h"

#include "core/Building.h"
#include "core/EmergencyVehicle.h"
#include "core/Road.h"
#include "core/SimulationEngine.h"
#include "core/UtilityFacility.h"
#include "ui/Theme.h"

#include <QFormLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace dr::ui {

namespace {
QString conditionColor(Condition c)
{
    switch (c) {
    case Condition::Normal:      return QStringLiteral("#22c55e");
    case Condition::OnFire:      return QStringLiteral("#ef4444");
    case Condition::FireDamaged: return QStringLiteral("#f59e0b");
    case Condition::Accident:    return QStringLiteral("#ff8a3d");
    case Condition::Failed:      return QStringLiteral("#c084fc");
    }
    return {};
}

QLabel* makeTitle(const QString& text)
{
    auto* l = new QLabel(text.toUpper());
    l->setObjectName(QStringLiteral("panelTitle"));
    return l;
}

void clearForm(QFormLayout* form)
{
    while (form->rowCount() > 0)
        form->removeRow(0);
}
} // namespace

EntityInfoPanel::EntityInfoPanel(const SimulationEngine& engine, QWidget* parent)
    : QFrame(parent), m_engine(engine)
{
    setObjectName(QStringLiteral("panel"));
    setMinimumWidth(250);
    setMaximumWidth(310);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(6);

    layout->addWidget(makeTitle(tr("Selected entity")));
    m_header = new QLabel;
    m_header->setObjectName(QStringLiteral("sectionTitle"));
    m_header->setWordWrap(true);
    m_subHeader = new QLabel;
    m_subHeader->setObjectName(QStringLiteral("muted"));
    m_subHeader->setWordWrap(true);
    layout->addWidget(m_header);
    layout->addWidget(m_subHeader);

    m_form = new QFormLayout;
    m_form->setHorizontalSpacing(12);
    m_form->setVerticalSpacing(5);
    layout->addLayout(m_form);
    layout->addStretch(1);

    layout->addWidget(makeTitle(tr("City overview")));
    m_overview = new QFormLayout;
    m_overview->setVerticalSpacing(4);
    layout->addLayout(m_overview);
    refresh();
}

void EntityInfoPanel::showEntity(const QString& id)
{
    m_id = id;
    refresh();
}

void EntityInfoPanel::addRow(const QString& label, const QString& value, const QString& color)
{
    auto* name = new QLabel(label);
    name->setObjectName(QStringLiteral("muted"));
    auto* val = new QLabel(color.isEmpty() ? value
                                           : QStringLiteral("<span style='color:%1'>%2</span>").arg(color, value));
    val->setObjectName(QStringLiteral("value"));
    val->setWordWrap(true);
    val->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_form->addRow(name, val);
}

void EntityInfoPanel::refresh()
{
    clearForm(m_form);
    const CityEntity* e = m_engine.displayedCity().find(m_id);
    if (!e) {
        m_header->setText(tr("Nothing selected"));
        m_subHeader->setText(tr("Click a building, road or vehicle on the map."));
    } else {
        m_header->setText(e->name());
        m_subHeader->setText(QStringLiteral("%1  -  %2%3")
                                 .arg(e->id(), e->typeLabel(),
                                      m_engine.isHistorical() ? tr("  -  historical state") : QString()));
        // Choose the detail view from the dynamic type of the entity.
        if (const auto* b = dynamic_cast<const Building*>(e))
            describeBuilding(*b);
        else if (const auto* r = dynamic_cast<const Road*>(e))
            describeRoad(*r);
        else if (const auto* v = dynamic_cast<const EmergencyVehicle*>(e))
            describeVehicle(*v);
    }
    refreshOverview();
}

void EntityInfoPanel::describeBuilding(const Building& b)
{
    addRow(tr("ID"), b.id());
    addRow(tr("Type"), b.typeLabel());
    addRow(tr("Floors"), QString::number(b.floors()));
    addRow(tr("Condition"), toString(b.condition()), conditionColor(b.condition()));
    addRow(tr("Integrity"), QStringLiteral("%1 %").arg(b.integrity()),
           b.integrity() >= 80 ? QStringLiteral("#22c55e")
                               : (b.integrity() >= 50 ? QStringLiteral("#f59e0b") : QStringLiteral("#ef4444")));
    if (const auto* u = dynamic_cast<const UtilityFacility*>(&b)) {
        addRow(tr("Service"), toString(u->service()));
        addRow(tr("Service status"), u->isOnline() ? tr("Online") : tr("OFFLINE"),
               u->isOnline() ? QStringLiteral("#22c55e") : QStringLiteral("#c084fc"));
        addRow(tr("Service radius"), QStringLiteral("%1 m").arg(u->serviceRadius()));
    }
    describeIncidentOn(b.id());
}

void EntityInfoPanel::describeRoad(const Road& r)
{
    addRow(tr("ID"), r.id());
    addRow(tr("Lanes"), QString::number(r.lanes()));
    addRow(tr("Length"), QStringLiteral("%1 m").arg(qRound(r.length())));
    addRow(tr("Condition"), toString(r.condition()), conditionColor(r.condition()));
    addRow(tr("Traffic"), r.isBlocked() ? tr("BLOCKED") : tr("Open"),
           r.isBlocked() ? QStringLiteral("#ef4444") : QStringLiteral("#22c55e"));
    describeIncidentOn(r.id());
}

void EntityInfoPanel::describeVehicle(const EmergencyVehicle& v)
{
    const City& city = m_engine.displayedCity();
    addRow(tr("ID"), v.id());
    addRow(tr("Status"), toString(v.status()),
           v.isAvailable() ? QStringLiteral("#22c55e")
                           : (v.status() == VehicleStatus::Dispatched ? QStringLiteral("#60a5fa")
                                                                      : QStringLiteral("#ff8a3d")));
    const CityEntity* base = city.find(v.baseId());
    addRow(tr("Base"), base ? base->name() : v.baseId());
    const Point2D pos = v.positionAt(m_engine.displayedTime());
    addRow(tr("Position"), QStringLiteral("(%1, %2)").arg(qRound(pos.x())).arg(qRound(pos.y())));
    addRow(tr("Speed"), QStringLiteral("%1 m/min").arg(qRound(v.speed())));
    if (!v.assignedIncident().isEmpty()) {
        const Incident* inc = city.incident(v.assignedIncident());
        const CityEntity* target = inc ? city.find(inc->targetId()) : nullptr;
        addRow(tr("Assigned to"), QStringLiteral("%1%2").arg(v.assignedIncident(),
                                                            target ? QStringLiteral(" - ") + target->name() : QString()));
        if (v.status() == VehicleStatus::Dispatched)
            addRow(tr("ETA"), v.eta().toString());
    } else {
        addRow(tr("Assigned to"), tr("None"));
    }
    QStringList roles;
    for (EventType t : {EventType::Fire, EventType::Accident, EventType::InfrastructureFailure})
        if (v.canRespondTo(t))
            roles << QStringLiteral("%1 (%2)").arg(toString(t), toString(v.roleFor(t)).toLower());
    addRow(tr("Responds to"), roles.join(QStringLiteral("<br>")));
}

void EntityInfoPanel::describeIncidentOn(const QString& entityId)
{
    const City& city = m_engine.displayedCity();
    if (const Incident* inc = city.openIncidentOn(entityId)) {
        addRow(tr("Incident"), QStringLiteral("%1 - %2 (%3)").arg(inc->id(), toString(inc->type()), inc->severityLabel()),
               theme::eventColor(inc->type()).name());
        addRow(tr("Incident status"), toString(inc->status()));
        addRow(tr("Started"), inc->startedAt().toString());
        addRow(tr("Responders"), inc->responders().isEmpty() ? tr("None yet") : inc->responders().join(QStringLiteral(", ")));
        return;
    }
    int past = 0;
    for (const Incident& i : city.incidents())
        past += (i.targetId() == entityId) ? 1 : 0;
    addRow(tr("Incident"), past ? tr("None open (%1 resolved)").arg(past) : tr("None"));
}

void EntityInfoPanel::refreshOverview()
{
    clearForm(m_overview);
    const City& city = m_engine.displayedCity();
    int available = 0, offline = 0, blocked = 0, burning = 0;
    for (const EmergencyVehicle* v : city.all<EmergencyVehicle>())
        available += v->isAvailable() ? 1 : 0;
    for (const UtilityFacility* u : city.all<UtilityFacility>())
        offline += u->isOnline() ? 0 : 1;
    for (const Road* r : city.all<Road>())
        blocked += r->isBlocked() ? 1 : 0;
    for (const Building* b : city.all<Building>())
        burning += b->condition() == Condition::OnFire ? 1 : 0;

    auto row = [this](const QString& k, const QString& v) {
        auto* key = new QLabel(k);
        key->setObjectName(QStringLiteral("muted"));
        auto* val = new QLabel(v);
        val->setObjectName(QStringLiteral("value"));
        m_overview->addRow(key, val);
    };
    row(tr("Entities"), QString::number(city.entityCount()));
    row(tr("Open incidents"), QString::number(city.openIncidentCount()));
    row(tr("Buildings on fire"), QString::number(burning));
    row(tr("Roads blocked"), QString::number(blocked));
    row(tr("Utilities offline"), QString::number(offline));
    row(tr("Units available"), QStringLiteral("%1 / %2").arg(available).arg(city.all<EmergencyVehicle>().size()));
}

} // namespace dr::ui
