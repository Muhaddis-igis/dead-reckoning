#include "ui/CityView.h"

#include "core/Building.h"
#include "core/City.h"
#include "core/EmergencyVehicle.h"
#include "core/Road.h"
#include "core/SimulationEngine.h"
#include "core/UtilityFacility.h"
#include "ui/Theme.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>
#include <algorithm>

namespace dr::ui {

namespace {
QPointF qp(const Point2D& p) { return {p.x(), p.y()}; }
QRectF qr(const Rect2D& r) { return {r.x(), r.y(), r.width(), r.height()}; }
} // namespace

CityView::CityView(const SimulationEngine& engine, QWidget* parent) : QWidget(parent), m_engine(engine)
{
    setMouseTracking(true);
    setMinimumSize(640, 400);
    setAttribute(Qt::WA_OpaquePaintEvent);
    connect(&m_engine, &SimulationEngine::cityChanged, this, qOverload<>(&QWidget::update));
    connect(&m_engine, &SimulationEngine::clockChanged, this, qOverload<>(&QWidget::update));
    connect(&m_pulse, &QTimer::timeout, this, [this] {
        m_phase = std::fmod(m_phase + 0.04, 1.0);
        if (m_engine.displayedCity().openIncidentCount() > 0)
            update();
    });
    m_pulse.start(50);
}

void CityView::setSelectedId(const QString& id)
{
    if (id == m_selectedId)
        return;
    m_selectedId = id;
    update();
}

void CityView::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateTransform();
}

void CityView::updateTransform()
{
    const double margin = 12.0;
    const double sx = (width() - 2 * margin) / City::WorldWidth;
    const double sy = (height() - 2 * margin) / City::WorldHeight;
    const double s = std::max(0.05, std::min(sx, sy));
    const double ox = (width() - City::WorldWidth * s) / 2.0;
    const double oy = (height() - City::WorldHeight * s) / 2.0;
    m_toScreen = QTransform(s, 0, 0, s, ox, oy);
    m_toWorld = m_toScreen.inverted();
}

QString CityView::entityAt(const QPointF& screenPos) const
{
    const QPointF w = m_toWorld.map(screenPos);
    const City& city = m_engine.displayedCity();
    // Moving vehicles are drawn at their interpolated position: test those first.
    const SimTime now = m_engine.displayedTime();
    for (const EmergencyVehicle* v : city.all<EmergencyVehicle>())
        if (distance(v->positionAt(now), Point2D(w.x(), w.y())) <= 16.0)
            return v->id();
    const CityEntity* e = city.find(Point2D(w.x(), w.y()));
    return e ? e->id() : QString();
}

void CityView::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return QWidget::mousePressEvent(event);
    const QString id = entityAt(event->position());
    setSelectedId(id);
    emit entitySelected(id);
}

void CityView::mouseMoveEvent(QMouseEvent* event)
{
    const QString id = entityAt(event->position());
    if (id != m_hoverId) {
        m_hoverId = id;
        setCursor(id.isEmpty() ? Qt::ArrowCursor : Qt::PointingHandCursor);
        update();
    }
    if (const CityEntity* e = m_engine.displayedCity().find(id))
        QToolTip::showText(event->globalPosition().toPoint(),
                           QStringLiteral("<b>%1</b> (%2)<br>%3").arg(e->name(), e->id(), e->statusSummary()), this);
    else
        QToolTip::hideText();
}

void CityView::leaveEvent(QEvent* event)
{
    m_hoverId.clear();
    update();
    QWidget::leaveEvent(event);
}

void CityView::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), theme::Window);

    const City& city = m_engine.displayedCity();
    p.setTransform(m_toScreen);

    drawGround(p, city);
    for (const Road* r : city.all<Road>())
        drawRoad(p, *r);
    for (const Building* b : city.all<Building>()) // includes UtilityFacility (polymorphism)
        drawBuilding(p, *b);
    drawIncidents(p, city);
    for (const EmergencyVehicle* v : city.all<EmergencyVehicle>())
        drawVehicle(p, *v);
    if (!m_hoverId.isEmpty() && m_hoverId != m_selectedId)
        drawHighlight(p, city, m_hoverId, QColor(255, 255, 255, 90));
    if (!m_selectedId.isEmpty())
        drawHighlight(p, city, m_selectedId, theme::Select);

    p.resetTransform();
    drawLegend(p);
    if (m_engine.isHistorical())
        drawHistoricalOverlay(p);
}

void CityView::drawGround(QPainter& p, const City& city) const
{
    const QRectF world(0, 0, City::WorldWidth, City::WorldHeight);
    p.fillRect(world, theme::Ground);

    // Faint survey grid every 50 world units.
    p.setPen(QPen(QColor(255, 255, 255, 10), 1.0 / m_toScreen.m11()));
    for (int x = 0; x <= int(City::WorldWidth); x += 50)
        p.drawLine(QPointF(x, 0), QPointF(x, City::WorldHeight));
    for (int y = 0; y <= int(City::WorldHeight); y += 50)
        p.drawLine(QPointF(0, y), QPointF(City::WorldWidth, y));

    // City blocks: the area enclosed by the road network.
    double minX = 1e9, minY = 1e9, maxX = -1e9, maxY = -1e9;
    for (const Road* r : city.all<Road>()) {
        minX = std::min({minX, r->start().x(), r->end().x()});
        maxX = std::max({maxX, r->start().x(), r->end().x()});
        minY = std::min({minY, r->start().y(), r->end().y()});
        maxY = std::max({maxY, r->start().y(), r->end().y()});
    }
    if (minX < maxX) {
        p.setPen(Qt::NoPen);
        p.setBrush(theme::Block);
        p.drawRoundedRect(QRectF(minX, minY, maxX - minX, maxY - minY), 6, 6);
    }

    // Decorative river along the east edge and park strip on the west edge.
    QPainterPath river;
    river.moveTo(1325, 0);
    river.cubicTo(1300, 250, 1370, 500, 1320, City::WorldHeight);
    p.setPen(QPen(QColor(0x12, 0x2e, 0x4a), 46, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    p.drawPath(river);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0x12, 0x2a, 0x1f));
    p.drawRoundedRect(QRectF(14, 150, 40, 580), 10, 10);
}

void CityView::drawRoad(QPainter& p, const Road& road) const
{
    const QLineF line(qp(road.start()), qp(road.end()));
    const bool accident = road.condition() == Condition::Accident;

    p.setPen(QPen(theme::RoadEdge, road.width() + 4, Qt::SolidLine, Qt::SquareCap));
    p.drawLine(line);
    p.setPen(QPen(accident ? QColor(0x4a, 0x1c, 0x1c) : theme::Road, road.width(), Qt::SolidLine, Qt::SquareCap));
    p.drawLine(line);

    QPen mark(accident ? theme::Warning : theme::LaneMark, accident ? 4.0 : 1.6, Qt::CustomDashLine, Qt::FlatCap);
    mark.setDashPattern(accident ? QVector<qreal>{2, 2} : QVector<qreal>{6, 6});
    p.setPen(mark);
    p.drawLine(line);

    if (road.isBlocked()) {
        // Barrier bars across both ends of the blocked segment.
        const QPointF dir = (line.p2() - line.p1()) / std::max(1.0, line.length());
        const QPointF normal(-dir.y(), dir.x());
        const double half = road.width() / 2.0;
        p.setPen(QPen(theme::Danger, 5, Qt::SolidLine, Qt::FlatCap));
        for (double t : {0.12, 0.88}) {
            const QPointF c = line.pointAt(t);
            p.drawLine(c - normal * half, c + normal * half);
        }
    }
}

void CityView::drawBuilding(QPainter& p, const Building& b) const
{
    const QRectF r = qr(b.footprint());
    const auto* utility = dynamic_cast<const UtilityFacility*>(&b);
    QColor fill = theme::buildingFill(b.buildingType());
    QColor edge = fill.lighter(140);

    switch (b.condition()) {
    case Condition::OnFire: {
        // Glow around the burning building, pulsing with the animation phase.
        const double glow = 26 + 10 * std::sin(m_phase * 6.283185307);
        QRadialGradient g(r.center(), std::max(r.width(), r.height()) / 2 + glow);
        g.setColorAt(0.0, QColor(255, 120, 40, 150));
        g.setColorAt(1.0, QColor(255, 60, 20, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(g);
        p.drawRect(r.adjusted(-glow, -glow, glow, glow));
        fill = QColor(0xdc, 0x4a, 0x1e);
        edge = QColor(0xff, 0xb0, 0x60);
        break;
    }
    case Condition::FireDamaged:
        fill = QColor(0x33, 0x26, 0x20);
        edge = QColor(0x8a, 0x5a, 0x3a);
        break;
    case Condition::Failed:
        fill = QColor(0x2a, 0x1f, 0x3d);
        edge = QColor(0xc0, 0x84, 0xfc);
        break;
    default:
        break;
    }

    // Outage area of a failed utility (service radius, dashed).
    if (utility && !utility->isOnline()) {
        QPen ring(QColor(0xc0, 0x84, 0xfc, 140), 2, Qt::DashLine);
        p.setPen(ring);
        p.setBrush(QColor(0xc0, 0x84, 0xfc, 18));
        p.drawEllipse(r.center(), utility->serviceRadius(), utility->serviceRadius());
    }

    p.setPen(QPen(edge, 1.5));
    p.setBrush(fill);
    p.drawRoundedRect(r, 3, 3);
    // Roof detail: an inner outline gives a simple top-down 3D impression.
    p.setPen(QPen(fill.darker(130), 1.2));
    p.setBrush(fill.lighter(108));
    p.drawRoundedRect(r.adjusted(7, 7, -7, -7), 2, 2);
    if (b.condition() == Condition::Failed) {
        p.setBrush(QBrush(QColor(0xc0, 0x84, 0xfc, 90), Qt::BDiagPattern));
        p.setPen(Qt::NoPen);
        p.drawRect(r.adjusted(7, 7, -7, -7));
    }

    // Type symbol in the centre.
    const QPointF c = r.center();
    if (b.buildingType() == BuildingType::Hospital && b.condition() == Condition::Normal) {
        p.setPen(Qt::NoPen);
        p.setBrush(theme::Danger);
        p.drawRect(QRectF(c.x() - 5, c.y() - 16, 10, 32));
        p.drawRect(QRectF(c.x() - 16, c.y() - 5, 32, 10));
    } else {
        QString symbol;
        if (utility)
            symbol = utility->service() == ServiceType::Power   ? QStringLiteral("PWR")
                   : utility->service() == ServiceType::Water   ? QStringLiteral("H2O")
                                                                : QStringLiteral("TEL");
        else if (b.buildingType() == BuildingType::FireStation)
            symbol = QStringLiteral("FIRE");
        if (!symbol.isEmpty()) {
            QFont f(QStringLiteral("Segoe UI"), 1);
            f.setPixelSize(15);
            f.setBold(true);
            p.setFont(f);
            p.setPen(utility ? QColor(0xfa, 0xcc, 0x15) : QColor(0xfe, 0xca, 0xca));
            p.drawText(QRectF(c.x() - 40, c.y() - 12, 80, 24), Qt::AlignCenter, symbol);
        }
    }

    // Name label along the bottom edge.
    QFont lf(QStringLiteral("Segoe UI"), 1);
    lf.setPixelSize(11);
    p.setFont(lf);
    p.setPen(b.buildingType() == BuildingType::Hospital && b.condition() == Condition::Normal
                 ? QColor(0x1f, 0x29, 0x37) : QColor(0xe5, 0xe9, 0xf0, 200));
    const QRectF labelRect(r.left() + 6, r.bottom() - 19, r.width() - 12, 16);
    p.drawText(labelRect, Qt::AlignLeft | Qt::AlignVCenter,
               QFontMetrics(lf).elidedText(b.name(), Qt::ElideRight, int(labelRect.width())));
}

void CityView::drawIncidents(QPainter& p, const City& city) const
{
    for (const Incident& inc : city.incidents()) {
        if (!inc.isOpen())
            continue;
        const CityEntity* target = city.find(inc.targetId());
        if (!target)
            continue;
        const QPointF c = qp(target->position());
        const QColor col = theme::eventColor(inc.type());

        QColor ring = col;
        ring.setAlphaF(1.0 - m_phase);
        p.setPen(QPen(ring, 3));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(c, 16 + 22 * m_phase, 16 + 22 * m_phase);

        p.setPen(QPen(QColor(0x0b, 0x11, 0x20), 2));
        p.setBrush(col);
        p.drawEllipse(c, 15, 15);
        QFont f(QStringLiteral("Segoe UI"), 1);
        f.setPixelSize(20);
        f.setBold(true);
        p.setFont(f);
        p.setPen(QColor(0x0b, 0x11, 0x20));
        p.drawText(QRectF(c.x() - 15, c.y() - 15, 30, 30), Qt::AlignCenter, QStringLiteral("!"));

        f.setPixelSize(11);
        p.setFont(f);
        const QRectF tag(c.x() - 34, c.y() - 36, 68, 16);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x0b, 0x11, 0x20, 210));
        p.drawRoundedRect(tag, 3, 3);
        p.setPen(col);
        p.drawText(tag, Qt::AlignCenter, inc.id());
    }
}

void CityView::drawVehicle(QPainter& p, const EmergencyVehicle& v) const
{
    const QPointF pos = qp(v.positionAt(m_engine.displayedTime()));
    QColor fill, edge, letter;
    switch (v.status()) {
    case VehicleStatus::Available:
        fill = QColor(0x0f, 0x16, 0x25);
        edge = theme::Ok;
        letter = theme::Ok;
        break;
    case VehicleStatus::Dispatched:
        fill = theme::Info;
        edge = QColor(0xdb, 0xea, 0xfe);
        letter = QColor(0x0b, 0x11, 0x20);
        break;
    case VehicleStatus::OnScene:
        fill = theme::Accent;
        edge = QColor(0xff, 0xed, 0xd5);
        letter = QColor(0x0b, 0x11, 0x20);
        break;
    }

    if (v.status() != VehicleStatus::Available) {
        // Dispatch route from the home base to the incident (straight line, no routing).
        QPen route(fill, 2.0, Qt::DashLine);
        p.setPen(route);
        p.drawLine(qp(v.home()), qp(v.target()));
        p.setPen(Qt::NoPen);
        p.setBrush(fill);
        p.drawEllipse(qp(v.home()), 3, 3);
    }

    p.setPen(QPen(edge, 2.2));
    p.setBrush(fill);
    p.drawEllipse(pos, 11, 11);
    QFont f(QStringLiteral("Segoe UI"), 1);
    f.setPixelSize(13);
    f.setBold(true);
    p.setFont(f);
    p.setPen(letter);
    p.drawText(QRectF(pos.x() - 11, pos.y() - 11, 22, 22), Qt::AlignCenter, QString(v.markerLetter()));
}

void CityView::drawHighlight(QPainter& p, const City& city, const QString& id, const QColor& color) const
{
    const CityEntity* e = city.find(id);
    if (!e)
        return;
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(color, 3));
    if (const auto* b = dynamic_cast<const Building*>(e)) {
        p.drawRoundedRect(qr(b->footprint()).adjusted(-5, -5, 5, 5), 5, 5);
    } else if (const auto* r = dynamic_cast<const Road*>(e)) {
        QColor c = color;
        c.setAlpha(110);
        p.setPen(QPen(c, r->width() + 12, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(qp(r->start()), qp(r->end()));
    } else if (const auto* v = dynamic_cast<const Vehicle*>(e)) {
        p.drawEllipse(qp(v->positionAt(m_engine.displayedTime())), 17, 17);
    }
}

void CityView::drawLegend(QPainter& p) const
{
    struct Item { QColor color; QString text; bool circle; };
    const Item items[] = {
        {theme::buildingFill(BuildingType::Residential), tr("Building (normal)"), false},
        {QColor(0xdc, 0x4a, 0x1e), tr("On fire"), false},
        {QColor(0x33, 0x26, 0x20), tr("Fire damaged"), false},
        {QColor(0xc0, 0x84, 0xfc), tr("Utility failed"), false},
        {QColor(0x4a, 0x1c, 0x1c), tr("Road blocked"), false},
        {theme::Ok, tr("Unit available"), true},
        {theme::Info, tr("Unit en route"), true},
        {theme::Accent, tr("Unit on scene"), true},
    };
    // One horizontal strip in the empty band below South Avenue, so it never
    // covers buildings.
    QFont f = font();
    f.setPointSize(8);
    p.setFont(f);
    const QFontMetrics fm(f);
    double total = 16;
    for (const Item& it : items)
        total += 22 + fm.horizontalAdvance(it.text) + 14;
    const double h = 24;
    const QPointF worldBottom = m_toScreen.map(QPointF(City::WorldWidth / 2.0, City::WorldHeight));
    const QRectF box(std::max(8.0, (width() - total) / 2.0), std::min(height() - h - 6.0, worldBottom.y() - h - 10),
                     total, h);
    p.setPen(QPen(theme::Border, 1));
    p.setBrush(QColor(0x0b, 0x11, 0x20, 225));
    p.drawRoundedRect(box, 5, 5);
    double x = box.left() + 10;
    const double cy = box.center().y();
    for (const Item& it : items) {
        p.setPen(Qt::NoPen);
        p.setBrush(it.color);
        if (it.circle)
            p.drawEllipse(QPointF(x + 6, cy), 5, 5);
        else
            p.drawRect(QRectF(x, cy - 5, 12, 10));
        p.setPen(theme::Muted);
        const double tw = fm.horizontalAdvance(it.text);
        p.drawText(QRectF(x + 18, box.top(), tw + 4, h), Qt::AlignVCenter, it.text);
        x += 22 + tw + 14;
    }
}

void CityView::drawHistoricalOverlay(QPainter& p) const
{
    p.setPen(QPen(theme::Accent, 4));
    p.setBrush(Qt::NoBrush);
    p.drawRect(QRectF(rect()).adjusted(2, 2, -2, -2));

    const int idx = m_engine.historicalIndex();
    const QString text = tr("HISTORICAL VIEW  -  city reconstructed after event #%1 at %2  -  live clock %3")
                             .arg(idx + 1)
                             .arg(m_engine.displayedTime().toString(), m_engine.clock().toString());
    QFont f = font();
    f.setPointSize(10);
    f.setBold(true);
    p.setFont(f);
    const int w = QFontMetrics(f).horizontalAdvance(text) + 32;
    const QRectF banner((width() - w) / 2.0, 10, w, 28);
    p.setPen(Qt::NoPen);
    p.setBrush(theme::Accent);
    p.drawRoundedRect(banner, 5, 5);
    p.setPen(theme::Window);
    p.drawText(banner, Qt::AlignCenter, text);
}

} // namespace dr::ui
