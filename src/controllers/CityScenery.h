#pragma once
// Decorative scenery for the 3D view (sidewalks, crosswalks, street lights,
// trees, parks, benches, parked cars). It is derived from the road layout of
// the City but is *not* part of the simulation: none of it is selectable or
// stored in scenarios. Lists are plain QVariantMaps for QML Repeater3D.

#include <QVariantList>

namespace dr {
class City;
}

namespace dr::ui {

class CityScenery {
public:
    static CityScenery build(const City& city);
    // Imported maps: no street grid, so only lights and trees along the roads
    // and a ground plate for the mapped area.
    static CityScenery buildImported(const City& city);

    QVariantList sidewalks;     // {x, z, w, d}
    QVariantList intersections; // {x, z, size}
    QVariantList crosswalks;    // {x, z, w, d, angle}
    QVariantList lamps;         // {x, z, angle}
    QVariantList trees;         // {x, z, scale, tone}
    QVariantList parks;         // {x, z, w, d}
    QVariantList benches;       // {x, z, angle}
    QVariantList parkedCars;    // {x, z, angle, color}
    QVariantMap water;          // {x, z, w, d}
    QVariantMap ground;         // {w, d}: dark ground plane, centred on the origin
    QVariantMap land;           // {x, z, w, d}: mapped area of an imported city
};

} // namespace dr::ui
