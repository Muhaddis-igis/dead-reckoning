#include "controllers/MapImportController.h"

#include "controllers/SimulationController.h"
#include "models/Exceptions.h"

#include <QFileInfo>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <memory>
#include <variant>

namespace dr::ui {

namespace {
QString localPath(const QUrl& url)
{
    return url.isLocalFile() ? url.toLocalFile() : url.toString();
}

QVariantList toList(const QStringList& l)
{
    QVariantList out;
    for (const QString& s : l)
        out << s;
    return out;
}

QStringList toStrings(const QVariant& v)
{
    QStringList out;
    for (const QVariant& x : v.toList())
        out << x.toString();
    return out;
}

QVariantMap referenceOf(const GeoPackage& gpkg, const QString& buildingLayer)
{
    const LayerInfo* l = gpkg.layer(buildingLayer);
    if (!l || !l->hasExtent)
        return {};
    const Point2D c = l->extent.center();
    const SpatialRef srs = gpkg.spatialRef(l->srsId);
    return {{QStringLiteral("x"), c.x()},
            {QStringLiteral("y"), c.y()},
            {QStringLiteral("geographic"), srs.geographic},
            {QStringLiteral("text"), srs.geographic
                 ? QStringLiteral("%1, %2").arg(c.y(), 0, 'f', 6).arg(c.x(), 0, 'f', 6)
                 : QStringLiteral("E %1, N %2").arg(c.x(), 0, 'f', 1).arg(c.y(), 0, 'f', 1)}};
}
} // namespace

MapImportController::MapImportController(SimulationController& simulation, QObject* parent)
    : QObject(parent), m_simulation(simulation)
{
}

// --- settings <-> QVariantMap ------------------------------------------------------

QVariantMap MapImportController::toMap(const MapImportSettings& s)
{
    QVariantMap roles;
    for (auto it = s.valueRoles.cbegin(); it != s.valueRoles.cend(); ++it)
        roles.insert(it.key(), toString(it.value()));
    return {
        {QStringLiteral("path"), s.path},
        {QStringLiteral("buildingLayer"), s.buildingLayer},
        {QStringLiteral("roadLayer"), s.roadLayer},
        {QStringLiteral("typeFields"), toList(s.typeFields)},
        {QStringLiteral("valueRoles"), roles},
        {QStringLiteral("defaultRole"), toString(s.defaultRole)},
        {QStringLiteral("nameField"), s.nameField},
        {QStringLiteral("floorsField"), s.floorsField},
        {QStringLiteral("heightField"), s.heightField},
        {QStringLiteral("roadNameField"), s.roadNameField},
        {QStringLiteral("roadClassField"), s.roadClassField},
        {QStringLiteral("lanesField"), s.lanesField},
        {QStringLiteral("excludedRoadClasses"), toList(s.excludedRoadClasses)},
        {QStringLiteral("customReference"), s.customReference},
        {QStringLiteral("refX"), s.reference.x()},
        {QStringLiteral("refY"), s.reference.y()},
        {QStringLiteral("maxBuildings"), s.maxBuildings},
        {QStringLiteral("maxRoads"), s.maxRoads},
    };
}

MapImportSettings MapImportController::fromMap(const QVariantMap& m)
{
    MapImportSettings s;
    s.path = m.value(QStringLiteral("path")).toString();
    s.buildingLayer = m.value(QStringLiteral("buildingLayer")).toString();
    s.roadLayer = m.value(QStringLiteral("roadLayer")).toString();
    s.typeFields = toStrings(m.value(QStringLiteral("typeFields")));
    const QVariantMap roles = m.value(QStringLiteral("valueRoles")).toMap();
    for (auto it = roles.cbegin(); it != roles.cend(); ++it) {
        const MapRole r = mapRoleFromString(it.value().toString());
        if (r != MapRole::Default)
            s.valueRoles.insert(it.key(), r);
    }
    s.defaultRole = mapRoleFromString(m.value(QStringLiteral("defaultRole")).toString());
    if (s.defaultRole == MapRole::Default)
        s.defaultRole = MapRole::Residential;
    s.nameField = m.value(QStringLiteral("nameField")).toString();
    s.floorsField = m.value(QStringLiteral("floorsField")).toString();
    s.heightField = m.value(QStringLiteral("heightField")).toString();
    s.roadNameField = m.value(QStringLiteral("roadNameField")).toString();
    s.roadClassField = m.value(QStringLiteral("roadClassField")).toString();
    s.lanesField = m.value(QStringLiteral("lanesField")).toString();
    s.excludedRoadClasses = toStrings(m.value(QStringLiteral("excludedRoadClasses")));
    s.customReference = m.value(QStringLiteral("customReference")).toBool();
    s.reference = Point2D(m.value(QStringLiteral("refX")).toDouble(), m.value(QStringLiteral("refY")).toDouble());
    s.maxBuildings = std::clamp(m.value(QStringLiteral("maxBuildings"), 4000).toInt(), 10, 20000);
    s.maxRoads = std::clamp(m.value(QStringLiteral("maxRoads"), 3000).toInt(), 10, 20000);
    return s;
}

QVariantMap MapImportController::reportToMap(const ImportReport& r)
{
    QVariantList roles;
    for (auto it = r.roles.cbegin(); it != r.roles.cend(); ++it)
        roles << QVariantMap{{QStringLiteral("role"), it.key()}, {QStringLiteral("count"), it.value()}};
    return {
        {QStringLiteral("file"), r.file},
        {QStringLiteral("crs"), r.crs},
        {QStringLiteral("reference"), r.reference},
        {QStringLiteral("widthMetres"), qRound(r.widthMetres)},
        {QStringLiteral("heightMetres"), qRound(r.heightMetres)},
        {QStringLiteral("buildingsRead"), r.buildingsRead},
        {QStringLiteral("buildingsKept"), r.buildingsKept},
        {QStringLiteral("roadsRead"), r.roadsRead},
        {QStringLiteral("roadsKept"), r.roadsKept},
        {QStringLiteral("units"), r.units},
        {QStringLiteral("roles"), roles},
        {QStringLiteral("notes"), toList(r.notes)},
        {QStringLiteral("summary"), summary(r)},
    };
}

QString MapImportController::summary(const ImportReport& r)
{
    QStringList skipped;
    if (r.buildingsExcluded)
        skipped << tr("%1 skipped by role").arg(r.buildingsExcluded);
    if (r.buildingsTooSmall)
        skipped << tr("%1 under 20 m\u00B2").arg(r.buildingsTooSmall);
    if (r.buildingsInvalid)
        skipped << tr("%1 without usable geometry").arg(r.buildingsInvalid);
    QStringList roadSkips;
    if (r.roadsExcluded)
        roadSkips << tr("%1 not drivable").arg(r.roadsExcluded);
    if (r.roadsOutside)
        roadSkips << tr("%1 outside the area").arg(r.roadsOutside);
    if (r.roadsDisconnected)
        roadSkips << tr("%1 disconnected").arg(r.roadsDisconnected);
    QString text = tr("%1 buildings and %2 road sections from %3 (%4 x %5 m), %6 emergency units.")
                       .arg(r.buildingsKept).arg(r.roadsKept).arg(r.file)
                       .arg(qRound(r.widthMetres)).arg(qRound(r.heightMetres)).arg(r.units);
    if (!skipped.isEmpty())
        text += tr(" Buildings left out: %1.").arg(skipped.join(QStringLiteral(", ")));
    if (!roadSkips.isEmpty())
        text += tr(" Roads left out: %1.").arg(roadSkips.join(QStringLiteral(", ")));
    return text;
}

// --- dialog support -------------------------------------------------------------------

QVariantMap MapImportController::inspect(const QUrl& file) const
{
    const QString path = localPath(file);
    try {
        const GeoPackage gpkg(path);
        QVariantList layers;
        for (const LayerInfo& l : gpkg.layers()) {
            QVariantList fields;
            for (const FieldInfo& f : l.fields)
                fields << f.name;
            layers << QVariantMap{{QStringLiteral("name"), l.name},
                                  {QStringLiteral("geometryType"), l.geometryType},
                                  {QStringLiteral("count"), l.featureCount},
                                  {QStringLiteral("polygonal"), l.isPolygonal()},
                                  {QStringLiteral("linear"), l.isLinear()},
                                  {QStringLiteral("crs"), gpkg.spatialRef(l.srsId).label()},
                                  {QStringLiteral("fields"), fields}};
        }
        const MapImportSettings s = MapImporter::suggest(gpkg);
        if (s.buildingLayer.isEmpty() || s.roadLayer.isEmpty())
            return {{QStringLiteral("ok"), false},
                    {QStringLiteral("error"), tr("%1 needs a polygon layer (buildings) and a line layer (roads).")
                                                  .arg(QFileInfo(path).fileName())}};
        return {{QStringLiteral("ok"), true},
                {QStringLiteral("path"), path},
                {QStringLiteral("fileName"), QFileInfo(path).fileName()},
                {QStringLiteral("layers"), layers},
                {QStringLiteral("settings"), toMap(s)},
                {QStringLiteral("reference"), referenceOf(gpkg, s.buildingLayer)}};
    } catch (const SimulationError& e) {
        return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), e.message()}};
    }
}

QVariantMap MapImportController::suggestFor(const QString& path, const QString& buildingLayer, const QString& roadLayer) const
{
    try {
        const GeoPackage gpkg(path);
        QVariantMap m = toMap(MapImporter::suggest(gpkg, buildingLayer, roadLayer));
        m.insert(QStringLiteral("reference"), referenceOf(gpkg, buildingLayer));
        return m;
    } catch (const SimulationError& e) {
        return {{QStringLiteral("error"), e.message()}};
    }
}

QVariantList MapImportController::fieldValues(const QString& path, const QString& layer, const QString& field) const
{
    QVariantList out;
    try {
        const GeoPackage gpkg(path);
        for (const ValueCount& vc : gpkg.distinctValues(layer, field))
            out << QVariantMap{{QStringLiteral("field"), field},
                               {QStringLiteral("value"), vc.value},
                               {QStringLiteral("count"), vc.count},
                               {QStringLiteral("role"), toString(MapImporter::suggestRole(field, vc.value))}};
    } catch (const SimulationError&) {
        // Unknown field or unreadable file: the dialog shows an empty list.
    }
    return out;
}

QVariantList MapImportController::roleOptions() const
{
    QVariantList out;
    for (MapRole r : {MapRole::Default, MapRole::Residential, MapRole::Commercial, MapRole::Office,
                      MapRole::Hospital, MapRole::FireStation, MapRole::Depot, MapRole::PowerUtility,
                      MapRole::WaterUtility, MapRole::TelecomUtility, MapRole::Exclude})
        out << QVariantMap{{QStringLiteral("key"), toString(r)},
                           {QStringLiteral("label"), r == MapRole::Default ? tr("Other (default)") : displayName(r)}};
    return out;
}

// --- import -------------------------------------------------------------------------------

void MapImportController::apply(ImportResult result)
{
    const QString text = summary(result.report);
    const QVariantMap report = reportToMap(result.report);
    m_simulation.loadImportedCity(std::move(result.city), result.report.file);
    emit finished(true, text, report);
}

void MapImportController::start(const QVariantMap& settings)
{
    if (m_busy)
        return;
    const MapImportSettings s = fromMap(settings);
    m_busy = true;
    emit busyChanged();

    // The worker opens its own GeoPackage connection (connections are per thread).
    // [CS-212: Advanced topics] std::variant: either an error text or a result
    using Outcome = std::variant<QString, std::shared_ptr<ImportResult>>;
    // [CS-212: Multithreading] QFutureWatcher delivers the result on the GUI thread
    auto* watcher = new QFutureWatcher<Outcome>(this);
    connect(watcher, &QFutureWatcher<Outcome>::finished, this, [this, watcher] {
        Outcome outcome = watcher->result();
        watcher->deleteLater();
        m_busy = false;
        emit busyChanged();
        if (const QString* error = std::get_if<QString>(&outcome))
            emit finished(false, *error, {});
        else
            apply(std::move(*std::get<std::shared_ptr<ImportResult>>(outcome)));
    });
    // [CS-212: Multithreading] the map import runs on a worker thread
    watcher->setFuture(QtConcurrent::run([s]() -> Outcome {
        try {
            return std::make_shared<ImportResult>(MapImporter::run(s));
        } catch (const SimulationError& e) {
            return e.message();
        } catch (const std::exception& e) {
            return QString::fromLocal8Bit(e.what());
        }
    }));
}

bool MapImportController::importWithDefaults(const QString& path, const QStringList& extraRoles, QString* error)
{
    try {
        MapImportSettings s;
        {
            const GeoPackage gpkg(path);
            s = MapImporter::suggest(gpkg);
        }
        for (const QString& entry : extraRoles) {
            const int first = int(entry.indexOf(QLatin1Char('=')));
            const int last = int(entry.lastIndexOf(QLatin1Char('=')));
            const MapRole role = mapRoleFromString(entry.mid(last + 1));
            if (first <= 0 || last <= first || role == MapRole::Default)
                throw GeoDataError(tr("Invalid role mapping '%1' (expected field=value=Role)").arg(entry));
            const QString field = entry.left(first);
            if (!s.typeFields.contains(field))
                s.typeFields << field;
            s.valueRoles.insert(MapImportSettings::key(field, entry.mid(first + 1, last - first - 1)), role);
        }
        apply(MapImporter::run(s));
        return true;
    } catch (const SimulationError& e) {
        if (error)
            *error = e.message();
        return false;
    }
}

} // namespace dr::ui
