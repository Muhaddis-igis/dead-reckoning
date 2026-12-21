#include "geodata/GeoPackage.h"

#include "models/Exceptions.h"

#include <QAtomicInt>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace dr {

namespace {
// [CS-212: Multithreading] atomic counter: unique connection names from any thread
QAtomicInt g_connectionCounter;

QString lastError(const QSqlQuery& q)
{
    return q.lastError().text();
}
} // namespace

// --- small value types ----------------------------------------------------------

QString SpatialRef::label() const
{
    if (srsId == -1)
        return QStringLiteral("Undefined Cartesian (metres assumed)");
    if (srsId == 0)
        return QStringLiteral("Undefined geographic (degrees assumed)");
    const QString code_ = organization.isEmpty() ? QString::number(srsId)
                                                 : QStringLiteral("%1:%2").arg(organization.toUpper()).arg(code);
    return name.isEmpty() ? code_ : QStringLiteral("%1 (%2)").arg(name, code_);
}

bool LayerInfo::isPolygonal() const
{
    return geometryType.contains(QLatin1String("POLYGON"), Qt::CaseInsensitive)
        || geometryType.compare(QLatin1String("GEOMETRY"), Qt::CaseInsensitive) == 0;
}

bool LayerInfo::isLinear() const
{
    return geometryType.contains(QLatin1String("LINESTRING"), Qt::CaseInsensitive)
        || geometryType.contains(QLatin1String("CURVE"), Qt::CaseInsensitive)
        || geometryType.compare(QLatin1String("GEOMETRY"), Qt::CaseInsensitive) == 0;
}

bool LayerInfo::hasField(const QString& field) const
{
    for (const FieldInfo& f : fields)
        if (f.name == field)
            return true;
    return false;
}

// --- GeoPackage -----------------------------------------------------------------

QString GeoPackage::quoted(const QString& identifier)
{
    QString s = identifier;
    s.replace(QLatin1Char('"'), QLatin1String("\"\""));
    return QLatin1Char('"') + s + QLatin1Char('"');
}

GeoPackage::GeoPackage(const QString& path)
    : m_path(path), m_connection(QStringLiteral("dr_gpkg_%1").arg(g_connectionCounter.fetchAndAddRelaxed(1)))
{
    if (!QFileInfo::exists(path))
        throw GeoDataError(QStringLiteral("File not found: %1").arg(path));
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE")))
        throw GeoDataError(QStringLiteral("The Qt SQLite driver (qsqlite) is not available"));
    {
        // [CS-212: Database handling] open the GeoPackage (SQLite) read-only through Qt SQL
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connection);
        db.setDatabaseName(path);
        db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (!db.open()) {
            const QString err = db.lastError().text();
            db = QSqlDatabase();
            QSqlDatabase::removeDatabase(m_connection);
            throw GeoDataError(QStringLiteral("Cannot open %1: %2").arg(QFileInfo(path).fileName(), err));
        }
    }
    try {
        loadLayers();
    } catch (...) {
        { QSqlDatabase::database(m_connection, false).close(); }
        QSqlDatabase::removeDatabase(m_connection);
        throw;
    }
}

// [CS-212: Constructors and destructors] RAII: the destructor closes the database connection
GeoPackage::~GeoPackage()
{
    { QSqlDatabase::database(m_connection, false).close(); } // handle released before removal
    QSqlDatabase::removeDatabase(m_connection);
}

QSqlDatabase GeoPackage::database() const
{
    return QSqlDatabase::database(m_connection, false);
}

void GeoPackage::loadLayers()
{
    QSqlDatabase db = database();
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral("SELECT name FROM sqlite_master WHERE type='table' AND name='gpkg_contents'")) || !q.next())
        throw GeoDataError(QStringLiteral("%1 is not a GeoPackage (no gpkg_contents table)").arg(QFileInfo(m_path).fileName()));

    // [CS-212: Database handling] join of the GeoPackage metadata tables
    if (!q.exec(QStringLiteral(
            "SELECT c.table_name, g.column_name, g.geometry_type_name, g.srs_id, c.min_x, c.min_y, c.max_x, c.max_y "
            "FROM gpkg_contents c JOIN gpkg_geometry_columns g ON g.table_name = c.table_name "
            "WHERE c.data_type = 'features' ORDER BY c.table_name")))
        throw GeoDataError(QStringLiteral("Cannot read the layer list: %1").arg(lastError(q)));
    while (q.next()) {
        LayerInfo info;
        info.name = q.value(0).toString();
        info.geometryColumn = q.value(1).toString();
        info.geometryType = q.value(2).toString().toUpper();
        info.srsId = q.value(3).toInt();
        if (!q.value(4).isNull() && !q.value(7).isNull()) {
            const double x0 = q.value(4).toDouble(), y0 = q.value(5).toDouble();
            info.extent = Rect2D(x0, y0, q.value(6).toDouble() - x0, q.value(7).toDouble() - y0);
            info.hasExtent = info.extent.width() >= 0 && info.extent.height() >= 0;
        }
        m_layers.append(info);
    }
    if (m_layers.isEmpty())
        throw GeoDataError(QStringLiteral("%1 contains no feature layers").arg(QFileInfo(m_path).fileName()));

    for (LayerInfo& info : m_layers) {
        QSqlQuery cols(db);
        // [CS-212: Database handling] PRAGMA table_info lists the columns
        // PRAGMA cannot take bound parameters; the table name comes from gpkg_contents and is quoted.
        if (!cols.exec(QStringLiteral("PRAGMA table_info(%1)").arg(quoted(info.name))))
            throw GeoDataError(QStringLiteral("Cannot read the fields of %1: %2").arg(info.name, lastError(cols)));
        while (cols.next()) {
            const QString name = cols.value(1).toString();
            const QString type = cols.value(2).toString().toUpper();
            const bool pk = cols.value(5).toInt() > 0;
            if (pk && info.keyColumn.isEmpty() && type.contains(QLatin1String("INT")))
                info.keyColumn = name;
            else if (name.compare(info.geometryColumn, Qt::CaseInsensitive) != 0)
                info.fields.append(FieldInfo{name, type});
        }
        QSqlQuery count(db);
        if (count.exec(QStringLiteral("SELECT COUNT(*) FROM %1").arg(quoted(info.name))) && count.next())
            info.featureCount = count.value(0).toLongLong();
    }
}

const LayerInfo* GeoPackage::layer(const QString& name) const
{
    for (const LayerInfo& l : m_layers)
        if (l.name == name)
            return &l;
    return nullptr;
}

const LayerInfo& GeoPackage::requireLayer(const QString& name) const
{
    if (const LayerInfo* l = layer(name))
        return *l;
    throw GeoDataError(QStringLiteral("Layer '%1' does not exist in %2").arg(name, QFileInfo(m_path).fileName()));
}

SpatialRef GeoPackage::spatialRef(int srsId) const
{
    SpatialRef ref;
    ref.srsId = srsId;
    ref.geographic = srsId == 0; // GeoPackage: 0 = undefined geographic, -1 = undefined Cartesian
    if (srsId <= 0)
        return ref;

    QSqlQuery q(database());
    q.prepare(QStringLiteral("SELECT srs_name, organization, organization_coordsys_id, definition "
                             "FROM gpkg_spatial_ref_sys WHERE srs_id = ?"));
    q.addBindValue(srsId);
    if (!q.exec() || !q.next())
        return ref; // unknown id: treat as projected metres
    ref.name = q.value(0).toString();
    ref.organization = q.value(1).toString();
    ref.code = q.value(2).toInt();
    const QString def = q.value(3).toString().toUpper();

    const bool projected = def.contains(QLatin1String("PROJCS[")) || def.contains(QLatin1String("PROJCRS["));
    const bool geographic = def.contains(QLatin1String("GEOGCS[")) || def.contains(QLatin1String("GEOGCRS["))
                         || def.contains(QLatin1String("GEODCRS["));
    ref.geographic = (geographic && !projected)
                  || (def.isEmpty() && ref.organization.compare(QLatin1String("EPSG"), Qt::CaseInsensitive) == 0
                      && (ref.code == 4326 || ref.code == 4979 || ref.code == 4269));
    if (projected) {
        // The linear unit is the last UNIT[...] of the projected definition.
        const int unit = def.lastIndexOf(QLatin1String("UNIT["));
        const QString u = unit >= 0 ? def.mid(unit, 40) : QString();
        if (u.contains(QLatin1String("US SURVEY FOOT")) || u.contains(QLatin1String("FOOT_US")))
            ref.metresPerUnit = 1200.0 / 3937.0;
        else if (u.contains(QLatin1String("FOOT")) || u.contains(QLatin1String("FEET")))
            ref.metresPerUnit = 0.3048;
    }
    return ref;
}

QList<ValueCount> GeoPackage::distinctValues(const QString& layerName, const QString& field, int limit) const
{
    const LayerInfo& info = requireLayer(layerName);
    if (!info.hasField(field))
        throw GeoDataError(QStringLiteral("Layer '%1' has no field '%2'").arg(layerName, field));
    QSqlQuery q(database());
    // [CS-212: Database handling] prepared statement with GROUP BY and a bound LIMIT
    q.prepare(QStringLiteral("SELECT %1, COUNT(*) AS n FROM %2 WHERE %1 IS NOT NULL AND TRIM(%1) <> '' "
                             "GROUP BY %1 ORDER BY n DESC, %1 LIMIT ?")
                  .arg(quoted(field), quoted(layerName)));
    q.addBindValue(limit);
    if (!q.exec())
        throw GeoDataError(QStringLiteral("Cannot read values of %1.%2: %3").arg(layerName, field, lastError(q)));
    QList<ValueCount> out;
    while (q.next())
        out.append(ValueCount{q.value(0).toString().trimmed(), q.value(1).toLongLong()});
    return out;
}

void GeoPackage::readFeatures(const QString& layerName, const QStringList& fields,
                              const std::function<void(Feature&)>& sink) const
{
    const LayerInfo& info = requireLayer(layerName);
    QStringList columns{info.keyColumn.isEmpty() ? QStringLiteral("rowid") : quoted(info.keyColumn),
                        quoted(info.geometryColumn)};
    for (const QString& f : fields) {
        if (!info.hasField(f)) // only names that really are columns reach the SQL text
            throw GeoDataError(QStringLiteral("Layer '%1' has no field '%2'").arg(layerName, f));
        columns << quoted(f);
    }
    QSqlQuery q(database());
    q.setForwardOnly(true);
    if (!q.exec(QStringLiteral("SELECT %1 FROM %2").arg(columns.join(QStringLiteral(", ")), quoted(layerName))))
        throw GeoDataError(QStringLiteral("Cannot read layer %1: %2").arg(layerName, lastError(q)));
    while (q.next()) {
        Feature f;
        f.fid = q.value(0).toLongLong();
        try {
            f.geometry = WkbReader::parseGeoPackage(q.value(1).toByteArray());
        } catch (const GeoDataError&) {
            f.geometryError = true; // reported and skipped by the importer
        }
        for (int i = 0; i < fields.size(); ++i) {
            const QVariant v = q.value(2 + i);
            f.values << (v.isNull() ? QString() : v.toString().trimmed());
        }
        sink(f);
    }
}

} // namespace dr
