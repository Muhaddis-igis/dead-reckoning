#include "geodata/MapImporter.h"

#include "models/Building.h"
#include "models/EmergencyVehicle.h"
#include "models/Exceptions.h"
#include "models/Road.h"
#include "models/RoadNetwork.h"
#include "models/UtilityFacility.h"

#include <QFileInfo>
#include <QHash>
#include <QSet>
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>

namespace dr {

namespace {

constexpr double K = LocalFrame::UnitsPerMetre;
constexpr double kMinBuildingArea = 20.0 * K * K;   // 20 m2 in world units
constexpr double kAreaMargin = 120.0 * K;           // roads kept up to 120 m beyond the buildings
constexpr double kRoadSimplify = 0.5 * K;           // 0.5 m
constexpr double kJunctionSnap = 3.0 * K;           // road end within 3 m of another road: joined
constexpr double kMinRoadLength = 2.0 * K;
constexpr int kMaxBasesPerRole = 6;
constexpr int kUnitsPerBase = 2;

struct RawBuilding {
    qint64 fid = 0;
    Ring ring; // world units
    MapRole role = MapRole::Default;
    QString name;
    int floors = -1;
    double heightMetres = -1.0;
    QString source;
};

struct RawRoad {
    qint64 fid = 0;
    Polyline line; // world units
    QString name;
    QString cls;
    int lanes = -1;
};

int toInt(const QString& s, int fallback)
{
    bool ok = false;
    const double v = QString(s).replace(QLatin1Char(','), QLatin1Char('.')).toDouble(&ok);
    return ok ? int(std::lround(v)) : fallback;
}

double toMetres(const QString& s)
{
    // "12", "12.5", "12 m" are all accepted.
    QString t = s.trimmed().toLower();
    t.remove(QLatin1Char('m'));
    bool ok = false;
    const double v = t.trimmed().replace(QLatin1Char(','), QLatin1Char('.')).toDouble(&ok);
    return ok ? v : -1.0;
}

QString pretty(QString s)
{
    s.replace(QLatin1Char('_'), QLatin1Char(' '));
    if (!s.isEmpty())
        s[0] = s[0].toUpper();
    return s;
}

using VertexKey = QPair<qint64, qint64>;
VertexKey keyOf(const Point2D& p)
{
    return {qint64(std::llround(p.x() * 100.0)), qint64(std::llround(p.y() * 100.0))};
}

// Douglas-Peucker on the stretches between vertices that other roads share,
// so simplification never removes a junction.
Polyline simplifyKeepingJunctions(const Polyline& line, const QHash<VertexKey, int>& uses)
{
    Polyline out;
    Polyline run{line.front()};
    for (std::size_t i = 1; i < line.size(); ++i) {
        run.push_back(line[i]);
        if (i + 1 == line.size() || uses.value(keyOf(line[i])) > 1) {
            const Polyline s = simplify(run, kRoadSimplify);
            out.insert(out.end(), out.empty() ? s.begin() : s.begin() + 1, s.end());
            run = {line[i]};
        }
    }
    return out;
}

// Liang-Barsky clipping of a polyline against a rectangle; may return several pieces.
std::vector<Polyline> clipToRect(const Polyline& line, const Rect2D& r)
{
    std::vector<Polyline> out;
    Polyline cur;
    auto flush = [&] {
        if (cur.size() >= 2)
            out.push_back(cur);
        cur.clear();
    };
    for (std::size_t i = 1; i < line.size(); ++i) {
        const Point2D a = line[i - 1], b = line[i];
        const double dx = b.x() - a.x(), dy = b.y() - a.y();
        double t0 = 0.0, t1 = 1.0;
        auto edge = [&](double p, double q) {
            if (p == 0.0)
                return q >= 0.0;
            const double t = q / p;
            if (p < 0.0) {
                if (t > t1) return false;
                t0 = std::max(t0, t);
            } else {
                if (t < t0) return false;
                t1 = std::min(t1, t);
            }
            return true;
        };
        const bool visible = edge(-dx, a.x() - r.x()) && edge(dx, r.x() + r.width() - a.x())
                          && edge(-dy, a.y() - r.y()) && edge(dy, r.y() + r.height() - a.y());
        if (!visible) {
            flush();
            continue;
        }
        const Point2D p0 = a + (b - a) * t0;
        const Point2D p1 = a + (b - a) * t1;
        if (cur.empty() || distance(cur.back(), p0) > 1e-6) {
            flush();
            cur.push_back(p0);
        }
        cur.push_back(p1);
        if (t1 < 1.0)
            flush();
    }
    flush();
    return out;
}

Point2D projectOnSegment(const Point2D& p, const Point2D& a, const Point2D& b)
{
    const Point2D ab = b - a;
    const double len2 = ab.x() * ab.x() + ab.y() * ab.y();
    if (len2 <= 0.0)
        return a;
    const double t = std::clamp(((p.x() - a.x()) * ab.x() + (p.y() - a.y()) * ab.y()) / len2, 0.0, 1.0);
    return a + ab * t;
}

// Joins road ends that stop on (or just short of) another road: the end is
// moved onto that road and a shared vertex is inserted there, so the road
// network sees an intersection. Returns the number of vertices inserted.
int joinTJunctions(std::vector<RawRoad>& roads)
{
    int inserted = 0;
    std::vector<Rect2D> boxes;
    for (const RawRoad& r : roads)
        boxes.push_back(boundsOf(r.line));
    for (std::size_t i = 0; i < roads.size(); ++i) {
        for (int end = 0; end < 2; ++end) {
            Point2D& e = end == 0 ? roads[i].line.front() : roads[i].line.back();
            double bestDist = kJunctionSnap;
            std::size_t bestRoad = 0, bestSeg = 0;
            bool found = false;
            for (std::size_t j = 0; j < roads.size(); ++j) {
                const Rect2D& b = boxes[j];
                if (j == i || e.x() < b.x() - kJunctionSnap || e.x() > b.x() + b.width() + kJunctionSnap
                    || e.y() < b.y() - kJunctionSnap || e.y() > b.y() + b.height() + kJunctionSnap)
                    continue;
                const Polyline& l = roads[j].line;
                for (std::size_t k = 1; k < l.size(); ++k) {
                    const double d = distanceToSegment(e, l[k - 1], l[k]);
                    if (d < bestDist) {
                        bestDist = d;
                        bestRoad = j;
                        bestSeg = k;
                        found = true;
                    }
                }
            }
            if (!found)
                continue;
            Polyline& l = roads[bestRoad].line;
            const Point2D q = projectOnSegment(e, l[bestSeg - 1], l[bestSeg]);
            if (distance(q, l[bestSeg - 1]) < 1.0)
                e = l[bestSeg - 1];
            else if (distance(q, l[bestSeg]) < 1.0)
                e = l[bestSeg];
            else {
                l.insert(l.begin() + std::ptrdiff_t(bestSeg), q);
                e = q;
                ++inserted;
            }
        }
    }
    return inserted;
}

// Cuts every road at the points it shares with another road, so each road
// entity is one section between two junctions (as in the built-in city) and
// an accident closes only that section.
std::vector<RawRoad> splitAtJunctions(const std::vector<RawRoad>& roads)
{
    QHash<VertexKey, int> uses;
    for (const RawRoad& r : roads)
        for (const Point2D& p : r.line)
            ++uses[keyOf(p)];
    std::vector<RawRoad> out;
    for (const RawRoad& r : roads) {
        Polyline cur{r.line.front()};
        for (std::size_t i = 1; i < r.line.size(); ++i) {
            cur.push_back(r.line[i]);
            const bool last = i + 1 == r.line.size();
            if (last || uses.value(keyOf(r.line[i])) > 1) {
                if (pathLength(cur) > 1e-6) {
                    RawRoad piece = r;
                    piece.line = cur;
                    out.push_back(std::move(piece));
                }
                cur = {r.line[i]};
            }
        }
    }
    return out;
}

int lanesFor(const RawRoad& r, bool hasClassField)
{
    if (r.lanes >= 1)
        return std::clamp(r.lanes, 1, 6);
    if (!hasClassField)
        return 2;
    const QString c = r.cls.toLower();
    if (c.startsWith(QLatin1String("motorway")) || c.startsWith(QLatin1String("trunk"))
        || c.startsWith(QLatin1String("primary")))
        return 3;
    if (c.startsWith(QLatin1String("secondary")) || c.startsWith(QLatin1String("tertiary")))
        return 2;
    return 1;
}

int defaultFloors(MapRole role, qint64 fid)
{
    const int v = int(std::abs(fid) % 3);
    switch (role) {
    case MapRole::Residential: return 2 + v;
    case MapRole::Office:      return 3 + v;
    case MapRole::Hospital:    return 4;
    default:                   return 2;
    }
}

BuildingType buildingTypeFor(MapRole role)
{
    switch (role) {
    case MapRole::Commercial:  return BuildingType::Commercial;
    case MapRole::Office:
    case MapRole::Depot:       return BuildingType::Office;
    case MapRole::Hospital:    return BuildingType::Hospital;
    case MapRole::FireStation: return BuildingType::FireStation;
    case MapRole::PowerUtility:
    case MapRole::WaterUtility:
    case MapRole::TelecomUtility: return BuildingType::Utility;
    default:                   return BuildingType::Residential;
    }
}

void addField(QStringList& list, const QString& f)
{
    if (!f.isEmpty() && !list.contains(f))
        list << f;
}

const QString* findField(const LayerInfo& layer, std::initializer_list<const char*> names)
{
    for (const char* n : names)
        for (const FieldInfo& f : layer.fields)
            if (f.name.compare(QLatin1String(n), Qt::CaseInsensitive) == 0)
                return &f.name;
    return nullptr;
}

} // namespace

// --- suggestions ------------------------------------------------------------------

bool MapImporter::isNonDrivable(const QString& roadClass)
{
    static const QStringList kWalkOnly = {
        QStringLiteral("footway"),   QStringLiteral("path"),       QStringLiteral("cycleway"),
        QStringLiteral("steps"),     QStringLiteral("pedestrian"), QStringLiteral("track"),
        QStringLiteral("bridleway"), QStringLiteral("corridor"),   QStringLiteral("elevator"),
        QStringLiteral("platform"),  QStringLiteral("proposed"),   QStringLiteral("construction"),
        QStringLiteral("abandoned"), QStringLiteral("raceway"),    QStringLiteral("sidewalk"),
        QStringLiteral("crossing"),  QStringLiteral("bus_stop"),   QStringLiteral("via_ferrata"),
        QStringLiteral("footpath"),  QStringLiteral("walkway"),    QStringLiteral("trail")};
    return kWalkOnly.contains(roadClass.trimmed().toLower());
}

QStringList MapImporter::suggestTypeFields(const LayerInfo& layer)
{
    // Common attribute names in OpenStreetMap, Geofabrik and municipal exports.
    static const char* const kCandidates[] = {"amenity", "emergency", "healthcare", "power", "man_made",
                                              "office", "shop", "building", "landuse", "fclass",
                                              "type", "class", "category", "use", "usage"};
    QStringList out;
    for (const char* c : kCandidates)
        if (const QString* f = findField(layer, {c}))
            addField(out, *f);
    return out;
}

MapRole MapImporter::suggestRole(const QString& field, const QString& value)
{
    const QString f = field.toLower();
    const QString v = value.trimmed().toLower();
    auto any = [&v](std::initializer_list<const char*> words) {
        for (const char* w : words)
            if (v == QLatin1String(w) || v.contains(QLatin1String(w)))
                return true;
        return false;
    };
    if (v.isEmpty() || v == QLatin1String("yes") || v == QLatin1String("no"))
        return MapRole::Default;
    if (any({"fire_station", "fire station", "firestation", "fire_brigade", "rescue_station"}))
        return MapRole::FireStation;
    if (any({"hospital", "clinic", "doctors", "health_centre", "health centre", "medical", "ambulance_station"}))
        return MapRole::Hospital;
    if (f == QLatin1String("power") || any({"substation", "power_plant", "transformer", "generator", "power"}))
        return MapRole::PowerUtility;
    if (any({"water_tower", "water_works", "waterworks", "pumping_station", "wastewater", "water_tank",
             "reservoir_covered", "storage_tank"}))
        return MapRole::WaterUtility;
    if (any({"telephone_exchange", "telecom", "communications", "data_center", "exchange"}))
        return MapRole::TelecomUtility;
    if (any({"depot", "maintenance"}))
        return MapRole::Depot;
    if (any({"roof", "carport", "construction", "ruins", "demolished", "collapsed", "disused"}))
        return MapRole::Exclude;
    if (f == QLatin1String("shop")
        || any({"retail", "supermarket", "mall", "marketplace", "restaurant", "cafe", "fast_food", "kiosk",
                "commercial", "hotel", "shop", "store", "bank", "fuel"}))
        return MapRole::Commercial;
    if (f == QLatin1String("office")
        || any({"office", "government", "townhall", "university", "college", "school", "library", "public",
                "civic", "police", "courthouse", "industrial", "warehouse"}))
        return MapRole::Office;
    if (any({"house", "residential", "apartments", "detached", "dormitory", "terrace", "bungalow", "hostel",
             "semidetached"}))
        return MapRole::Residential;
    return MapRole::Default;
}

MapImportSettings MapImporter::suggest(const GeoPackage& gpkg, const QString& buildingLayer, const QString& roadLayer)
{
    MapImportSettings s;
    s.path = gpkg.path();
    auto pick = [&](bool polygons, std::initializer_list<const char*> words) {
        const LayerInfo* fallback = nullptr;
        for (const LayerInfo& l : gpkg.layers()) {
            if (!(polygons ? l.isPolygonal() : l.isLinear()))
                continue;
            for (const char* w : words)
                if (l.name.contains(QLatin1String(w), Qt::CaseInsensitive))
                    return l.name;
            if (!fallback)
                fallback = &l;
        }
        return fallback ? fallback->name : QString();
    };
    s.buildingLayer = gpkg.layer(buildingLayer) ? buildingLayer : pick(true, {"build", "bldg", "structure"});
    s.roadLayer = gpkg.layer(roadLayer) ? roadLayer : pick(false, {"road", "street", "highway", "transport", "line"});

    if (const LayerInfo* b = gpkg.layer(s.buildingLayer)) {
        s.typeFields = suggestTypeFields(*b);
        for (const QString& field : s.typeFields)
            for (const ValueCount& vc : gpkg.distinctValues(b->name, field)) {
                const MapRole r = suggestRole(field, vc.value);
                if (r != MapRole::Default)
                    s.valueRoles.insert(MapImportSettings::key(field, vc.value), r);
            }
        if (const QString* f = findField(*b, {"name", "name_en", "bldg_name", "building_name"}))
            s.nameField = *f;
        if (const QString* f = findField(*b, {"building_levels", "building:levels", "levels", "floors", "storeys",
                                              "num_floors", "no_floors"}))
            s.floorsField = *f;
        if (const QString* f = findField(*b, {"height", "building_height", "height_m", "bldg_height"}))
            s.heightField = *f;
    }
    if (const LayerInfo* r = gpkg.layer(s.roadLayer)) {
        if (const QString* f = findField(*r, {"name", "name_en", "street", "road_name"}))
            s.roadNameField = *f;
        if (const QString* f = findField(*r, {"highway", "fclass", "class", "type", "road_type", "category"}))
            s.roadClassField = *f;
        if (const QString* f = findField(*r, {"lanes", "num_lanes"}))
            s.lanesField = *f;
        if (!s.roadClassField.isEmpty())
            for (const ValueCount& vc : gpkg.distinctValues(r->name, s.roadClassField))
                if (isNonDrivable(vc.value))
                    s.excludedRoadClasses << vc.value;
    }
    return s;
}

// --- import -----------------------------------------------------------------------

ImportResult MapImporter::run(const MapImportSettings& s)
{
    const GeoPackage gpkg(s.path);
    const LayerInfo& bl = gpkg.requireLayer(s.buildingLayer);
    const LayerInfo& rl = gpkg.requireLayer(s.roadLayer);
    if (!bl.isPolygonal())
        throw GeoDataError(QStringLiteral("Layer '%1' does not contain polygons (%2)").arg(bl.name, bl.geometryType));
    if (!rl.isLinear())
        throw GeoDataError(QStringLiteral("Layer '%1' does not contain lines (%2)").arg(rl.name, rl.geometryType));
    if (bl.srsId != rl.srsId)
        throw GeoDataError(QStringLiteral("The building and road layers use different coordinate systems "
                                          "(srs %1 and %2). Reproject one of them first.")
                               .arg(bl.srsId).arg(rl.srsId));
    const SpatialRef srs = gpkg.spatialRef(bl.srsId);

    ImportReport report;
    report.file = QFileInfo(s.path).fileName();
    report.crs = srs.label();

    // --- read buildings (source coordinates for now) ---------------------------------
    QStringList bFields;
    for (const QString& f : s.typeFields)
        addField(bFields, f);
    addField(bFields, s.nameField);
    addField(bFields, s.floorsField);
    addField(bFields, s.heightField);
    const int nameAt = int(bFields.indexOf(s.nameField));
    const int floorsAt = int(bFields.indexOf(s.floorsField));
    const int heightAt = int(bFields.indexOf(s.heightField));

    std::vector<RawBuilding> buildings;
    Rect2D sourceBox;
    bool haveBox = false;
    auto grow = [&](const std::vector<Point2D>& pts) {
        const Rect2D b = boundsOf(pts);
        if (!haveBox) {
            sourceBox = b;
            haveBox = true;
            return;
        }
        const double x0 = std::min(sourceBox.x(), b.x()), y0 = std::min(sourceBox.y(), b.y());
        const double x1 = std::max(sourceBox.x() + sourceBox.width(), b.x() + b.width());
        const double y1 = std::max(sourceBox.y() + sourceBox.height(), b.y() + b.height());
        sourceBox = Rect2D(x0, y0, x1 - x0, y1 - y0);
    };

    gpkg.readFeatures(bl.name, bFields, [&](Feature& f) {
        ++report.buildingsRead;
        // Largest polygon of the feature; holes (courtyards) are not modelled.
        const Ring* outer = nullptr;
        double best = 0.0;
        for (const auto& poly : f.geometry.polygons)
            if (!poly.empty() && poly.front().size() >= 4 && area(poly.front()) > best) {
                best = area(poly.front());
                outer = &poly.front();
            }
        if (f.geometryError || !outer) {
            ++report.buildingsInvalid;
            return;
        }
        RawBuilding b;
        b.fid = f.fid;
        QStringList tags;
        for (int i = 0; i < s.typeFields.size(); ++i) {
            const QString& value = f.values.at(int(bFields.indexOf(s.typeFields.at(i))));
            if (value.isEmpty())
                continue;
            tags << QStringLiteral("%1=%2").arg(s.typeFields.at(i), value);
            const MapRole r = s.roleOf(s.typeFields.at(i), value);
            if (priority(r) > priority(b.role))
                b.role = r;
        }
        if (b.role == MapRole::Default)
            b.role = s.defaultRole == MapRole::Default ? MapRole::Residential : s.defaultRole;
        if (b.role == MapRole::Exclude) {
            ++report.buildingsExcluded;
            return;
        }
        b.ring = cleanRing(*outer, 1e-12);
        b.name = nameAt >= 0 ? f.values.at(nameAt) : QString();
        b.floors = floorsAt >= 0 ? toInt(f.values.at(floorsAt), -1) : -1;
        b.heightMetres = heightAt >= 0 ? toMetres(f.values.at(heightAt)) : -1.0;
        tags << QStringLiteral("feature %1 of %2").arg(f.fid).arg(bl.name);
        b.source = tags.join(QStringLiteral(" \u00B7 "));
        grow(b.ring);
        buildings.push_back(std::move(b));
    });

    // --- read roads ----------------------------------------------------------------------
    QStringList rFields;
    addField(rFields, s.roadNameField);
    addField(rFields, s.roadClassField);
    addField(rFields, s.lanesField);
    const int rNameAt = int(rFields.indexOf(s.roadNameField));
    const int rClassAt = int(rFields.indexOf(s.roadClassField));
    const int rLanesAt = int(rFields.indexOf(s.lanesField));
    QSet<QString> excluded;
    for (const QString& c : s.excludedRoadClasses)
        excluded.insert(c.trimmed().toLower());

    std::vector<RawRoad> roads;
    gpkg.readFeatures(rl.name, rFields, [&](Feature& f) {
        ++report.roadsRead;
        const QString cls = rClassAt >= 0 ? f.values.at(rClassAt) : QString();
        if (!cls.isEmpty() && excluded.contains(cls.toLower())) {
            ++report.roadsExcluded;
            return;
        }
        if (f.geometryError || f.geometry.lines.empty()) {
            ++report.roadsInvalid;
            return;
        }
        for (const Polyline& part : f.geometry.lines) {
            if (part.size() < 2)
                continue;
            RawRoad r;
            r.fid = f.fid;
            r.line = part;
            r.cls = cls;
            r.name = rNameAt >= 0 ? f.values.at(rNameAt) : QString();
            r.lanes = rLanesAt >= 0 ? toInt(f.values.at(rLanesAt), -1) : -1;
            if (buildings.empty())
                grow(r.line);
            roads.push_back(std::move(r));
        }
    });

    if (buildings.empty())
        throw GeoDataError(QStringLiteral("No usable buildings in layer '%1' with these settings").arg(bl.name));
    if (roads.empty())
        throw GeoDataError(QStringLiteral("No usable roads in layer '%1' with these settings").arg(rl.name));

    // --- local coordinate system ----------------------------------------------------------
    const Point2D reference = s.customReference ? s.reference : sourceBox.center();
    if (srs.geographic && (std::abs(reference.x()) > 180.0 || std::abs(reference.y()) > 90.0))
        throw GeoDataError(QStringLiteral("The layers are declared as longitude/latitude but the coordinates "
                                          "are not degrees. Check the coordinate system of the file."));
    const Point2D anchor(City::WorldWidth / 2.0, City::WorldHeight / 2.0);
    const LocalFrame frame(reference, srs.geographic, srs.metresPerUnit, srs.label(), anchor);
    report.reference = srs.geographic
        ? QStringLiteral("%1, %2").arg(reference.y(), 0, 'f', 6).arg(reference.x(), 0, 'f', 6)
        : QStringLiteral("E %1, N %2").arg(reference.x(), 0, 'f', 1).arg(reference.y(), 0, 'f', 1);

    // --- buildings to world units, clean, trim ----------------------------------------------
    std::vector<RawBuilding> kept;
    for (RawBuilding& b : buildings) {
        Ring w;
        for (const Point2D& p : b.ring)
            w.push_back(frame.toWorld(p));
        w = cleanRing(w, 0.25 * K);
        if (w.size() < 3 || area(w) < kMinBuildingArea) {
            ++report.buildingsTooSmall;
            continue;
        }
        b.ring = std::move(w);
        kept.push_back(std::move(b));
    }
    auto centreDistance = [&anchor](const std::vector<Point2D>& pts) { return distance(boundsOf(pts).center(), anchor); };
    std::stable_sort(kept.begin(), kept.end(), [&](const RawBuilding& a, const RawBuilding& b) {
        return centreDistance(a.ring) < centreDistance(b.ring);
    });
    if (int(kept.size()) > s.maxBuildings) {
        report.buildingsTrimmed = int(kept.size()) - s.maxBuildings;
        kept.resize(std::size_t(s.maxBuildings));
    }
    if (kept.empty())
        throw GeoDataError(QStringLiteral("All buildings were smaller than 20 m\u00B2 or invalid"));

    std::vector<Point2D> allBuildingPts;
    for (const RawBuilding& b : kept)
        allBuildingPts.insert(allBuildingPts.end(), b.ring.begin(), b.ring.end());
    const Rect2D builtUp = boundsOf(allBuildingPts);
    const Rect2D roadArea(builtUp.x() - kAreaMargin, builtUp.y() - kAreaMargin,
                          builtUp.width() + 2 * kAreaMargin, builtUp.height() + 2 * kAreaMargin);

    // --- roads to world units, simplify (keeping junctions), clip, join ----------------------
    for (RawRoad& r : roads)
        for (Point2D& p : r.line)
            p = frame.toWorld(p);
    QHash<VertexKey, int> uses;
    for (const RawRoad& r : roads)
        for (const Point2D& p : r.line)
            ++uses[keyOf(p)];
    std::vector<RawRoad> pieces;
    for (RawRoad& r : roads) {
        const Polyline simple = simplifyKeepingJunctions(r.line, uses);
        const std::vector<Polyline> parts = clipToRect(simple, roadArea);
        if (parts.empty())
            ++report.roadsOutside;
        for (const Polyline& part : parts) {
            if (pathLength(part) < kMinRoadLength)
                continue;
            RawRoad piece = r;
            piece.line = part;
            pieces.push_back(std::move(piece));
        }
    }
    std::stable_sort(pieces.begin(), pieces.end(), [&](const RawRoad& a, const RawRoad& b) {
        return centreDistance(a.line) < centreDistance(b.line);
    });
    if (int(pieces.size()) > s.maxRoads) {
        report.roadsTrimmed = int(pieces.size()) - s.maxRoads;
        pieces.resize(std::size_t(s.maxRoads));
    }
    report.junctionsAdded = joinTJunctions(pieces);
    pieces = splitAtJunctions(pieces);

    // --- keep the main connected street network ------------------------------------------------
    const bool hasClass = !s.roadClassField.isEmpty();
    City streets;
    int roadNo = 0;
    QHash<QString, std::size_t> pieceOf;
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        const QString id = QStringLiteral("R-%1").arg(++roadNo, 4, 10, QLatin1Char('0'));
        streets.addEntity(std::make_unique<Road>(id, QString(), pieces[i].line, lanesFor(pieces[i], hasClass)));
        pieceOf.insert(id, i);
    }
    const std::vector<QStringList> groups = RoadNetwork(streets).components();
    if (groups.empty())
        throw GeoDataError(QStringLiteral("The road layer has no drivable roads inside the mapped area"));
    const QStringList& mainNetwork = groups.front();
    report.roadsDisconnected = int(pieces.size()) - int(mainNetwork.size());

    // --- build the city ---------------------------------------------------------------------
    City city(QStringLiteral("Custom map: %1").arg(QFileInfo(s.path).completeBaseName()));
    city.setFrame(frame);
    std::vector<Point2D> extent = allBuildingPts;

    // Roads keep the order of distance from the reference point; IDs are renumbered.
    std::vector<std::size_t> roadOrder;
    for (const QString& id : mainNetwork)
        roadOrder.push_back(pieceOf.value(id));
    std::sort(roadOrder.begin(), roadOrder.end());
    roadNo = 0;
    for (std::size_t i : roadOrder) {
        const RawRoad& r = pieces[i];
        const QString id = QStringLiteral("R-%1").arg(++roadNo, 4, 10, QLatin1Char('0'));
        const QString name = !r.name.isEmpty() ? r.name
                           : QStringLiteral("%1 road %2").arg(r.cls.isEmpty() ? QStringLiteral("Unnamed") : pretty(r.cls)).arg(roadNo);
        auto road = std::make_unique<Road>(id, name, r.line, lanesFor(r, hasClass), r.cls);
        QStringList tags;
        if (!r.cls.isEmpty())
            tags << QStringLiteral("%1=%2").arg(s.roadClassField, r.cls);
        tags << QStringLiteral("feature %1 of %2").arg(r.fid).arg(rl.name);
        road->setSourceInfo(tags.join(QStringLiteral(" \u00B7 ")));
        extent.insert(extent.end(), r.line.begin(), r.line.end());
        city.addEntity(std::move(road));
    }
    report.roadsKept = roadNo;

    struct Base {
        QString id;
        Point2D position;
    };
    std::vector<Base> fireBases, medicalBases, depotBases;
    int buildingNo = 0;
    QHash<int, int> perRole;
    for (RawBuilding& b : kept) {
        const QString id = QStringLiteral("B-%1").arg(++buildingNo, 4, 10, QLatin1Char('0'));
        const int roleNo = ++perRole[int(b.role)];
        const QString name = !b.name.isEmpty() ? b.name : QStringLiteral("%1 %2").arg(displayName(b.role)).arg(roleNo);
        int floors = b.floors;
        if (floors < 1 && b.heightMetres > 0.0)
            floors = int(std::lround(b.heightMetres / 3.2));
        if (floors < 1)
            floors = defaultFloors(b.role, b.fid);
        floors = std::clamp(floors, 1, 40);

        std::unique_ptr<Building> building;
        switch (b.role) {
        case MapRole::PowerUtility:
            building = std::make_unique<UtilityFacility>(id, name, ServiceType::Power, b.ring, 260);
            break;
        case MapRole::WaterUtility:
            building = std::make_unique<UtilityFacility>(id, name, ServiceType::Water, b.ring, 260);
            break;
        case MapRole::TelecomUtility:
            building = std::make_unique<UtilityFacility>(id, name, ServiceType::Telecom, b.ring, 260);
            break;
        default:
            building = std::make_unique<Building>(id, name, buildingTypeFor(b.role), b.ring, floors);
            break;
        }
        building->setSourceInfo(b.source);
        const Base base{id, building->position()};
        if (b.role == MapRole::FireStation)
            fireBases.push_back(base);
        else if (b.role == MapRole::Hospital)
            medicalBases.push_back(base);
        else if (b.role == MapRole::Depot)
            depotBases.push_back(base);
        report.roles[displayName(b.role)] += 1;
        city.addEntity(std::move(building));
    }
    report.buildingsKept = buildingNo;

    // --- bounds and travel scale -------------------------------------------------------------
    const Rect2D box = boundsOf(extent);
    city.setBounds(Rect2D(box.x() - 60, box.y() - 60, box.width() + 120, box.height() + 120));
    const double diagonal = std::hypot(city.bounds().width(), city.bounds().height());
    const double speedFactor = std::clamp(diagonal / std::hypot(City::WorldWidth, City::WorldHeight), 1.0, 6.0);
    report.speedFactor = speedFactor;
    report.widthMetres = box.width() / K;
    report.heightMetres = box.height() / K;

    // --- emergency units ----------------------------------------------------------------------
    const RoadNetwork network(city);
    const Point2D staging = network.snap(anchor);
    auto station = [&](std::vector<Base>& bases, const QString& role, const QString& unitPlural,
                       const std::function<std::unique_ptr<EmergencyVehicle>(int, const Point2D&, const QString&)>& make) {
        int n = 0;
        if (bases.empty()) {
            report.notes << QStringLiteral("No building is mapped as %1: %2 %3 start at a staging point on the "
                                           "road nearest the reference point.")
                                .arg(role).arg(kUnitsPerBase).arg(unitPlural);
            for (int k = 0; k < kUnitsPerBase; ++k)
                city.addEntity(make(++n, network.snap(staging + Point2D(k * 30.0, k * 30.0)), QString()));
        } else {
            if (int(bases.size()) > kMaxBasesPerRole) {
                report.notes << QStringLiteral("%1 buildings are mapped as %2; units are stationed at the %3 "
                                               "closest to the reference point.")
                                    .arg(bases.size()).arg(role).arg(kMaxBasesPerRole);
                bases.resize(kMaxBasesPerRole);
            }
            for (const Base& b : bases)
                for (int k = 0; k < kUnitsPerBase; ++k)
                    city.addEntity(make(++n, network.snap(b.position + Point2D(k * 26.0, k * 26.0)), b.id));
        }
        report.units += n;
    };
    auto prepare = [speedFactor](std::unique_ptr<EmergencyVehicle> v) {
        v->setSpeedFactor(speedFactor);
        return v;
    };
    station(fireBases, QStringLiteral("a fire station"), QStringLiteral("fire trucks"),
            [&](int n, const Point2D& home, const QString& base) {
                return prepare(std::make_unique<FireTruck>(QStringLiteral("V-F%1").arg(n),
                                                           QStringLiteral("Engine %1").arg(n), home, base));
            });
    station(medicalBases, QStringLiteral("a hospital"), QStringLiteral("ambulances"),
            [&](int n, const Point2D& home, const QString& base) {
                return prepare(std::make_unique<Ambulance>(QStringLiteral("V-A%1").arg(n),
                                                           QStringLiteral("Medic %1").arg(n), home, base));
            });
    station(depotBases, QStringLiteral("a repair depot"), QStringLiteral("repair crews"),
            [&](int n, const Point2D& home, const QString& base) {
                return prepare(std::make_unique<RepairCrew>(QStringLiteral("V-R%1").arg(n),
                                                            QStringLiteral("Utility Crew %1").arg(n), home, base));
            });

    if (report.roadsDisconnected > 0)
        report.notes << QStringLiteral("%1 road pieces are not connected to the main street network and were "
                                       "left out (vehicles could not reach them).")
                            .arg(report.roadsDisconnected);
    if (report.buildingsTrimmed > 0)
        report.notes << QStringLiteral("The file has more buildings than the limit of %1; the %2 farthest from "
                                       "the reference point were left out.")
                            .arg(s.maxBuildings).arg(report.buildingsTrimmed);

    return ImportResult{std::move(city), std::move(report)};
}

} // namespace dr
