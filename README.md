# DEAD RECKONING

**An Object-Oriented Urban Incident Simulation and Reconstruction System**

CS-212 Object-Oriented Programming, Complex Engineering Problem (BE-2025, 3rd semester), NUST IGIS.

> Every emergency happens somewhere. Understanding that place can change how we respond.

DEAD RECKONING is a Qt 6 desktop application with a 3D city built in Qt Quick 3D. You can start fires, road accidents and infrastructure failures, send emergency units along the street network, resolve incidents, and then go back to any point in the event history to see the city exactly as it was at that moment.

The city is either the built-in district or a **custom map** imported from a GeoPackage (`.gpkg`) with building footprints and road lines, for example an OpenStreetMap extract. The imported buildings and streets become the same kind of 3D city and run the same simulation.

![City with open incidents and units on the move](docs/screenshots/04_multiple_incidents.jpg)

## Purpose

Emergency response depends on place: which building is burning, which road is blocked, which station is closest. The project models a small city as C++ objects and records every change as an event. The live state is the result of those events, so any earlier state can be rebuilt by replaying them. This makes the history useful for reviewing a response afterwards, not just for reading it.

## Features

- **Built-in 3D city.** A 1400 × 860 m district with 17 road segments, 20 buildings (3 of them utilities) and 6 emergency units, plus decorative trees, street lights, parks and parked cars. Buildings have textured facades, lit windows and roof details.
- **Custom map from a GeoPackage.** *Custom map* in the top bar opens a `.gpkg` file and a four-step import dialog:
  1. *Layers & reference*: pick the polygon layer for buildings and the line layer for roads. Coordinates are turned into metres east and north of a reference point (by default the centre of the buildings). Longitude/latitude data uses the WGS 84 length of a degree at that latitude; projected data (UTM and similar) is only shifted.
  2. *Building roles*: tick the attribute fields that say what a building is (`building`, `amenity`, `healthcare`, `power` ...). Every value found is listed with its feature count, and you choose a role for it, e.g. `amenity = hospital` → Hospital, `amenity = fire_station` → Fire station. Common OpenStreetMap values are suggested. Roles are Residential, Commercial, Office / institution, Hospital, Fire station, Repair depot, Power / Water / Telecom utility, or Exclude.
  3. *Roads*: choose the name, class and lanes fields and which road classes vehicles can drive on (footways, paths and tracks are off by default).
  4. *Result*: counts of what was imported and left out, buildings per role, and notes.

  Each fire station, hospital and depot gets two units of its type (up to six bases per role). When no building has a station role, the units start at a staging point on the road nearest the reference point. Buildings are extruded from their real outlines, roads are drawn along their real centre lines, and unit speeds are scaled to the size of the area. Roads are split at junctions, road ends within 3 m of another road are joined to it, and only the largest connected street network is kept so every unit can reach every road. Import runs on a worker thread.
- **Camera.** Rotate, pan and zoom with the mouse or keyboard. *Overview* resets the view and *Focus camera* flies to the selected entity.
- **Selection.** Click a building, road or vehicle in 3D. The right panel shows its type, condition, integrity, status, route and incident.
- **Incidents** (left panel), each with its own valid targets:
  - **Fire** on a building. Flames and smoke are drawn with Qt Quick 3D particles. The building loses integrity by severity and becomes fire damaged once the fire is out.
  - **Road accident** on a road. The road is blocked and shows two crashed cars, debris and a flashing hazard light.
  - **Infrastructure failure** on a power, water or telecom facility (service goes offline in its radius) or on a road (the section is marked damaged and closed).
- **Dispatch.** Fire trucks, ambulances and repair crews each have a primary or support role per incident type. Units drive along the roads on a shortest-path route (Dijkstra over the road graph; blocked roads cost more). Status changes go Available → Responding → At Scene → Returning → Available. Arrivals and returns are recorded automatically.
- **Resolution** once a primary unit is on scene. All responders then drive back to base.
- **Event history** (bottom panel) with sequence number, time, event type, affected entity and description, plus a timeline of coloured event markers.
- **Historical reconstruction.** Click an event or drag along the timeline. The city is rebuilt by replaying the history up to that event and the view turns desaturated with an orange tint, so it is clearly marked as historical. The live simulation keeps running. *Return to latest* brings back the live state.
- **Simulation controls** (top bar): run/pause, 1×/2×/4× speed (1× is one simulated minute per second), *Built-in* (new scenario on the built-in city), *Custom map*, load and save.
- **JSON save and load.** A file holds the initial city (including imported outlines, road paths and the local coordinate frame), the full event history and the clock. Files written by version 2 (format 1) still load. Loading replays the events, so the saved history and the restored city cannot disagree. Saving runs on a worker thread.

## Technology stack

| Part | Used |
|---|---|
| Language | C++17 |
| Framework | Qt 6 (tested with 6.8.3) |
| Simulation core | Qt Core, Qt Concurrent |
| Interface | QML, Qt Quick, Qt Quick Controls, Qt Quick Dialogs, Qt Quick Effects |
| 3D | Qt Quick 3D, Qt Quick 3D Particles |
| Persistence | Qt JSON (`QJsonDocument`), `QSaveFile` |
| Map import | Qt SQL with the bundled SQLite driver (`QSQLITE`), own WKB geometry reader |
| Build | CMake 3.21+ (`qt_add_qml_module`) |
| Diagrams | PlantUML with Graphviz |
| Presentation | python-pptx |

GeoPackage files are SQLite databases. They are opened read-only through Qt SQL and the geometry blobs are decoded in `WkbReader`, so GDAL is not needed. There is no web service, networking or external asset. Textures and particle sprites are generated by `tools/make_textures.py`.

## Prerequisites

- Qt 6.5 or newer with the **Qt Quick 3D** module. In the Qt online installer (or `aqtinstall`) also select `qtquick3d` and `qtshadertools`.
- A C++17 compiler that matches the Qt kit (MinGW 13.1 for `mingw_64`, or MSVC 2022 for `msvc2022_64`).
- CMake 3.21+ and Ninja (or use Qt Creator).
- A GPU with OpenGL 3.3, Direct3D 11 or Vulkan support.

## Build and run

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=<Qt>/6.8.3/mingw_64
cmake --build build
./build/DeadReckoning          # the application
./build/dr_core_tests          # functional checks of the core and the map import (111 checks)
```

In Qt Creator, open `CMakeLists.txt` and select a Qt 6 kit that includes Qt Quick 3D.

On Windows, run from Qt Creator, put the Qt `bin` folder on `PATH`, or run `windeployqt --qmldir qml build/DeadReckoning.exe` so the Qt DLLs and QML modules are found.

`-DDR_BUILD_APP=OFF` builds only the core library and the tests, which needs Qt Core, Concurrent and Sql only.

Command-line options:

| Option | Effect |
|---|---|
| `--map <file.gpkg>` | Start on a custom map imported with the suggested layers, fields and roles |
| `--role field=value=Role` | Extra role for `--map`, repeatable, e.g. `--role "amenity=clinic=Hospital"` |
| `--capture <folder>` | Run a scripted session and write screenshots and a scenario file to the folder, then exit. With `--map` the session runs on that map, then walks through the import dialog and reloads the saved scenario |
| `--run <folder> [--seconds N]` | Run the clock live at 1x (one simulated minute per second) for N real seconds, default 180, with a timetable of incidents, dispatches and resolutions. Writes a screenshot every 15 s, `run_log.txt` and `live_scenario.json`, then exits |

Every image in `docs/screenshots` was made with `--capture` from the real application.

### Sample map

`samples/nust_h12.gpkg` is a small GeoPackage of the NUST H-12 campus in Islamabad (127 building polygons, 400 road lines, WGS 84) made from OpenStreetMap data by `tools/make_sample_gpkg.py` (needs geopandas and an internet connection; the application itself works offline). Map data © OpenStreetMap contributors, available under the [Open Database License](https://www.openstreetmap.org/copyright).

```bash
./build/DeadReckoning --map samples/nust_h12.gpkg
```

OpenStreetMap has no fire station or hospital tagged inside this area, so the units start at staging points unless you map a building to one of these roles in the dialog or with `--role`.

![Custom map imported from samples/nust_h12.gpkg](docs/screenshots/map_04_road_accident.jpg)

## How to use

| Input | Action |
|---|---|
| Left drag | Rotate the camera |
| Right or middle drag, Shift + left drag | Pan |
| Mouse wheel | Zoom |
| Left click | Select the building, road or vehicle under the cursor |
| W A S D / arrow keys | Pan |
| Q / E | Rotate |
| + / − | Zoom |
| Home | Overview |

1. Choose an incident type and severity in the left panel.
2. Click a target in the city. The panel says whether it is valid ("City General Hospital is a valid fire target").
3. Press **Initiate**. The incident appears under *Open incidents* and on the map.
4. Click the incident. Available suitable units are listed with their role (primary or support). Press **Dispatch** and watch the unit drive along its route.
5. When a primary unit is at the scene, press **Resolve**. The units return to base.
6. In the bottom panel, click an event or drag along the timeline to see the city at that moment. Press **Return to latest** to go back.
7. **Save** or **Load** in the top bar. `scenarios/demo_scenario.json` is a ready example.
8. **Custom map** opens a GeoPackage and the import dialog. **Built-in** goes back to the built-in city.

## Architecture

![System architecture](docs/uml/architecture_diagram.png)

| Layer | Folder | Main classes / files |
|---|---|---|
| Presentation (QML) | `qml/`, `qml/panels`, `qml/city`, `qml/components` | `Main.qml`, `CityScene.qml`, `TopBar`, `IncidentPanel`, `EntityPanel`, `HistoryPanel`, `FireEffect`, `VehicleNode` |
| Bridge | `src/controllers`, `src/rendering` | `SimulationController`, `MapImportController`, `MapListModel`, `EntityPresenter`, `CityScenery`, `FootprintGeometry`, `RoadGeometry` |
| Simulation | `src/simulation`, `src/investigation` | `SimulationEngine`, `EventLogger`, `OrderedLog<T>`, `Investigation` |
| Domain model | `src/models`, `src/events` | `City`, `CityEntity` hierarchy, `Incident`, `RoadNetwork`, `LocalFrame`, `Shapes`, `SimTime`, `Event` hierarchy |
| Data | `src/persistence`, `src/geodata` | `ScenarioRepository`, `GeoPackage`, `WkbReader`, `MapImporter`, `MapImportSettings` |

The core library `dr_core` depends only on Qt Core, Concurrent and Sql, so it builds and is tested without any GUI. Imported buildings and roads are meshed in C++ (`QQuick3DGeometry`): footprints are extruded with an ear-clipped roof, roads are ribbons along their centre lines with round joints. QML never touches domain classes. `SimulationController` exposes list models, properties and `Q_INVOKABLE` methods, and `EntityPresenter` turns entities into plain rows. `MapListModel` emits `dataChanged` for updated rows instead of resetting, so the 3D nodes are kept while vehicles move. Vehicle positions are computed from route, departure time and speed, so a replayed state always has the same positions.

### UML

- [Class diagram](docs/uml/class_diagram.png) with attributes, operations and multiplicities ([overview](docs/uml/class_overview.png))
- [Use case diagram](docs/uml/use_case_diagram.png)
- [System architecture diagram](docs/uml/architecture_diagram.png)

The `.puml` sources are next to the images. `tools/render_uml.ps1` renders them to PNG and SVG (needs Java, `plantuml.jar` and Graphviz).

### How reconstruction works

1. The initial city is stored when a scenario starts.
2. Every state change is an `Event` that is applied to the city and appended to an `OrderedLog`.
3. To view event *k*, `Investigation` deep-copies the initial city (using virtual `clone()`) and replays events 0..k.
4. The history is only read during replay, so it cannot be corrupted. Returning to the latest state shows the live city again.

Every action is applied to a copy of the city first. If a rule rejects it, the live state and the history stay unchanged and the interface shows the reason.

## OOP and course outline coverage

| Topic | Where |
|---|---|
| Abstraction | Pure virtual interfaces in `CityEntity`, `Vehicle`, `EmergencyVehicle`, `Event`, `IncidentEvent` |
| Encapsulation | Private state changed only through operations (`Building::ignite()`, `Road::recordDamage()`, `Vehicle::dispatch()`); QML sees only presenter rows |
| Inheritance (multilevel) | `CityEntity → Building → UtilityFacility`, `CityEntity → Vehicle → EmergencyVehicle → FireTruck`, `Event → IncidentEvent → FireEvent` |
| Polymorphism | `acceptsIncident()`, `roleFor()`, `apply()`, `resolveIncident()`, `clone()`, `toJson()`, `baseSpeed()` called through base pointers; `FootprintGeometry` and `RoadGeometry` override `QQuick3DGeometry` |
| Pointers | `std::unique_ptr` ownership, `std::shared_ptr` log entries, observer pointers from `City::find()`, `dynamic_cast` |
| Constructors / destructors | Protected base constructors, copy constructors, copy-and-swap assignment, virtual destructor with a live-object counter, RAII database connection in `GeoPackage` (opened in the constructor, removed in the destructor, copying deleted) |
| Composition / aggregation / association | `City` owns entities and incidents; `SimulationEngine` owns cities and log; `Investigation` refers to them without owning |
| Objects as arguments / return values | `newScenario(City)`, `Investigation::reconstructAt()` returns a `City`, `RoadNetwork::route()` returns a `Route` |
| const, this, static | Const member functions, self-assignment checks, `CityEntity::liveCount()`, `SimTime::ScenarioStart` |
| Operator overloading | `SimTime` (`++`, `+`, `+=`, `-`, `<`, `==`), `Point2D` (`+`, `-`, `*`, `==`), `City::operator[]`, `OrderedLog::operator[]` |
| Friend functions / classes | `distance()`, `operator<<`, `swap()`, `friend class ScenarioRepository` |
| Function overloading | `toString()` for every enum, `City::find(id)` / `find(point)`, `reconstructAt(index)` / `reconstructAt(time)` |
| Templates | `OrderedLog<T>`, `City::findAs<T>()`, `City::all<T>()`, `parseEnum<>()`, `WkbReader::read<T>()` |
| Exception handling | `SimulationError` → `InvalidTargetError`, `InvalidOperationError`, `PersistenceError` → `GeoDataError`; caught in `SimulationController` and `MapImportController` and shown in the UI |
| Event-driven programming | Qt signals and slots, `Q_PROPERTY` notifications, QML mouse and key handlers, `QTimer` clock |
| File handling | JSON scenarios through `QSaveFile` and `QFile`; binary geometry (WKB) parsing |
| Database handling | GeoPackage (SQLite) read through Qt SQL: `gpkg_contents`, `gpkg_geometry_columns`, `gpkg_spatial_ref_sys`, `PRAGMA table_info`, `value counts with COUNT(*) ... GROUP BY` with quoted identifiers |
| Multithreading | `ScenarioRepository::saveAsync()` and the map import with `QtConcurrent::run` and `QFutureWatcher` (the worker opens its own database connection) |
| Namespaces | `dr`, `dr::ui` |

Scenarios are stored as JSON. The database is used for reading map data only.

## Repository layout

```
CMakeLists.txt
src/models/          city entities, incidents, road network, time, exceptions
src/events/          event hierarchy (incidents, dispatch, arrival, return, resolution)
src/simulation/      SimulationEngine, EventLogger, OrderedLog<T>
src/investigation/   replay-based reconstruction
src/persistence/     JSON save and load
src/geodata/         GeoPackage reader, WKB parser, import settings and MapImporter
src/rendering/       QQuick3DGeometry meshes for footprints and road paths
src/controllers/     C++ to QML bridge (controller, list model, presenter, scenery)
src/main.cpp         QML engine start-up, --map, --capture and --run
qml/                 Main.qml, Theme.qml, panels/, city/ (3D scene), components/
assets/              generated textures and particle sprites (compiled into the binary)
tools/               make_textures.py, make_sample_gpkg.py, render_uml.ps1
tests/               dr_core_tests functional checks
scenarios/           example scenario file
samples/             nust_h12.gpkg sample map (OpenStreetMap)
docs/                presentation, UML diagrams, screenshots
```

## Presentation

`docs/DeadReckoning_Presentation.pptx` is the viva deck. It is generated by `docs/presentation/build_presentation.py` (needs `python-pptx` and Pillow) from the screenshots in `docs/screenshots` and the diagrams in `docs/uml`.

## Scope

This is an educational simulation. It has no disaster physics, networking or link to real emergency services. Routing is a shortest path over the street graph (12 nodes in the built-in city, a few hundred on the sample map).

Limits of the map import:

- Only GeoPackage files are read (no Shapefile or GeoJSON). Curved geometry types are not supported.
- Polygon holes (courtyards) are ignored; buildings use their outer ring. Buildings under 20 m² are left out.
- At most 4000 buildings and 3000 road sections are kept (changeable in the dialog); larger files keep the features nearest the reference point.
- Roads more than 120 m beyond the outermost buildings are cut off, and roads not connected to the largest street network are left out.
- Heights come from a floors or height field when one is mapped, otherwise from the role. All textures, models and effects are made in this project; no third-party assets or branding are used. The sample map data is from OpenStreetMap (ODbL).
