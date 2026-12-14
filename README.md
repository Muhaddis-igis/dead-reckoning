# DEAD RECKONING

**An Object-Oriented Urban Incident Simulation and Reconstruction System**

CS-212 Object-Oriented Programming, Complex Engineering Problem (BE-2025, 3rd semester), NUST IGIS.

DEAD RECKONING is a Qt 6 desktop application that simulates a small top-down city. You can start fires, road accidents and utility failures, dispatch emergency units, resolve incidents, and then go back to any point in the event history to see the city exactly as it was at that moment.

![Application screenshot](docs/screenshots/04_multiple_incidents.png)

## Features

- Predefined 2D city: 17 road segments, 20 buildings (3 of them utilities) and 6 emergency units at fixed coordinates.
- Click to select buildings, roads and vehicles. Hover tooltips and a details panel show their state.
- Three incident types, each with its own valid targets:
  - **Fire** on any building (on fire → fire damaged, integrity drops by severity).
  - **Road accident** on a road (road blocked).
  - **Infrastructure failure** on a power, water or telecom utility (service offline in its radius).
- Dispatch of fire trucks, ambulances and repair crews. Each unit has a primary or support role per incident type. Travel time comes from straight-line distance and unit speed. Arrival is recorded automatically.
- Resolution once a primary unit is on scene. Units return to base.
- Chronological event history with time, event type, affected entity and description.
- Historical reconstruction: pick an event (slider, table row or double-click) and the city is rebuilt by replaying the history up to that point. The view is clearly marked as historical. Press **Esc** or *Return to latest* to go back.
- JSON save and load. Saving runs on a worker thread.

## Build and run

Requirements: CMake 3.21+, a C++17 compiler and Qt 6 (Core, Concurrent, Widgets). Tested with Qt 6.8.3 and MinGW 13.1 on Windows.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=<path-to-Qt>/6.8.3/mingw_64
cmake --build build
./build/DeadReckoning          # the application
./build/dr_core_tests          # functional checks of the simulation core
```

In Qt Creator, open `CMakeLists.txt` and select a Qt 6 kit.

On Windows, either run from Qt Creator or put the Qt `bin` folder on `PATH` (or run `windeployqt build/DeadReckoning.exe`) so the Qt DLLs are found.

`DeadReckoning --capture <folder>` runs a short scripted session and writes screenshots plus a scenario file to the folder. The images in `docs/screenshots` were made this way.

## How to use

1. Click a building or road. The left panel says whether it is a valid target for the chosen incident type.
2. Choose type and severity, then press **Initiate incident**.
3. Select the incident under *Open incidents*, select a unit (suitable units are tagged *primary* or *support*) and press **Dispatch**.
4. When a primary unit has arrived (the clock runs at 1 simulated minute per second; Space pauses it), press **Resolve**.
5. In the bottom panel, move the slider or double-click an event and press **Reconstruct state**.
6. *File → Save / Open* stores or restores the whole scenario. `scenarios/demo_scenario.json` is a ready example.

## Architecture

| Layer | Folder | Main classes |
|---|---|---|
| Presentation | `src/ui` | `MainWindow`, `CityView`, `IncidentPanel`, `EntityInfoPanel`, `EventHistoryPanel` |
| Business logic | `src/core` | `SimulationEngine`, `City`, `CityEntity` hierarchy, `Event` hierarchy, `EventLogger`, `Investigation` |
| Data | `src/data` | `ScenarioRepository` (JSON with `QJsonDocument`, `QSaveFile`, `QtConcurrent`) |

The core library (`dr_core`) depends only on QtCore, so it builds and runs without widgets. The GUI asks the engine for actions through signals and slots. The engine reports changes with the `cityChanged`, `eventRecorded`, `viewModeChanged` and `clockChanged` signals. Views only get a `const` reference to the engine.

### Class hierarchies

```
CityEntity (abstract)                Event (abstract)
├── Building                         ├── IncidentEvent (abstract)
│   └── UtilityFacility              │   ├── FireEvent
├── Road                             │   ├── AccidentEvent
└── Vehicle (abstract)               │   └── InfrastructureFailureEvent
    └── EmergencyVehicle (abstract)  ├── DispatchEvent
        ├── FireTruck                ├── ArrivalEvent
        ├── Ambulance                └── ResolutionEvent
        └── RepairCrew
```

### How reconstruction works

1. The initial city is stored when a scenario starts.
2. Every state change is an `Event` that is applied to the city and appended to an `OrderedLog`.
3. To view event *k*, `Investigation` deep-copies the initial city (using virtual `clone()`) and replays events 0..k.
4. The history itself is only read during replay, so it cannot be corrupted. Returning to the latest state shows the live city again.

Every action is applied to a copy of the city first. If a rule rejects it, the live state and the history stay unchanged.

## OOP and course outline coverage

| Topic | Where |
|---|---|
| Abstraction | Pure virtual interfaces in `CityEntity`, `Vehicle`, `EmergencyVehicle`, `Event`, `IncidentEvent` |
| Encapsulation | Private state with controlled operations (`Building::ignite()`, `Road::recordAccident()`), const access for views |
| Inheritance | `CityEntity → Building → UtilityFacility`, `Vehicle → EmergencyVehicle → FireTruck`, `Event → IncidentEvent → FireEvent` |
| Polymorphism | `acceptsIncident()`, `roleFor()`, `apply()`, `resolveIncident()`, `clone()`, `toJson()` called through base pointers |
| Pointers | `std::unique_ptr` ownership, observer pointers from `City::find()`, `dynamic_cast` |
| Constructors / destructors | Protected base constructors, copy constructors, virtual destructor with a live-object counter |
| Composition | `City` owns entities and incidents; `SimulationEngine` owns cities, log and clock |
| Objects as arguments / return values | `newScenario(City)`, `Investigation::reconstructAt()` returns a `City` |
| const, this, static | Const member functions, self-assignment checks, `CityEntity::liveCount()`, `SimTime::ScenarioStart` |
| Operator overloading | `SimTime` (`++`, `+`, `+=`, `-`, `<`, `==`), `Point2D` (`+`, `-`, `*`, `==`), `City::operator[]` |
| Friend functions / classes | `distance()`, `operator<<`, `swap()`, `friend class ScenarioRepository` |
| Function overloading | `toString()` for every enum, `City::find(id)` / `find(point)`, `reconstructAt(index)` / `reconstructAt(time)` |
| Templates | `OrderedLog<T>`, `City::findAs<T>()`, `City::all<T>()`, `parseEnum<>()` |
| Exception handling | `SimulationError` → `InvalidTargetError`, `InvalidOperationError`, `PersistenceError` |
| Event-driven programming | Qt signals/slots, mouse events, `QTimer` clock |
| File handling | JSON scenarios |
| Multithreading | `ScenarioRepository::saveAsync()` via `QtConcurrent::run` |
| Namespaces | `dr`, `dr::ui`, `dr::ui::theme` |

There is no database. As agreed in the project scope, the JSON data layer stores scenarios instead.

## Repository layout

```
CMakeLists.txt
src/core/        simulation model and rules (no GUI)
src/data/        JSON persistence
src/ui/          Qt Widgets interface
src/main.cpp
tests/           dr_core_tests functional checks
scenarios/       example scenario file
docs/            presentation (.pptx), its generator script, screenshots
```

## Presentation

`docs/DeadReckoning_Presentation.pptx` is the viva deck. It is generated by `docs/presentation/build_presentation.py` (needs `python-pptx`) from the screenshots in `docs/screenshots`.

## Scope

This is an educational simulation. It has no real GIS data, routing, disaster physics, networking or links to real emergency services. Visual direction is inspired by top-down incident-management games such as *112 Operator*; no assets or branding are copied.
