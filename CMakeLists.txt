cmake_minimum_required(VERSION 3.21)

project(DeadReckoning
    VERSION 2.0.0
    DESCRIPTION "Object-oriented urban incident simulation and reconstruction (Qt Quick 3D)"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Concurrent Sql)
qt_standard_project_setup(REQUIRES 6.5)

# ---------------------------------------------------------------------------
# Business logic + data layer. Depends on QtCore and QtSql only (no QML, no 3D),
# so the simulation and the map import can be compiled and tested on their own.
# ---------------------------------------------------------------------------
add_library(dr_core STATIC
    src/models/Types.h              src/models/Types.cpp
    src/models/Geometry.h
    src/models/Shapes.h             src/models/Shapes.cpp
    src/models/LocalFrame.h         src/models/LocalFrame.cpp
    src/models/SimTime.h            src/models/SimTime.cpp
    src/models/Exceptions.h
    src/models/CityEntity.h         src/models/CityEntity.cpp
    src/models/Building.h           src/models/Building.cpp
    src/models/UtilityFacility.h    src/models/UtilityFacility.cpp
    src/models/Road.h               src/models/Road.cpp
    src/models/Vehicle.h            src/models/Vehicle.cpp
    src/models/EmergencyVehicle.h   src/models/EmergencyVehicle.cpp
    src/models/Incident.h           src/models/Incident.cpp
    src/models/City.h               src/models/City.cpp
    src/models/DefaultCity.cpp
    src/models/RoadNetwork.h        src/models/RoadNetwork.cpp
    src/events/Event.h              src/events/Event.cpp
    src/events/IncidentEvents.h     src/events/IncidentEvents.cpp
    src/events/ResponseEvents.h     src/events/ResponseEvents.cpp
    src/simulation/OrderedLog.h
    src/simulation/EventLogger.h    src/simulation/EventLogger.cpp
    src/simulation/SimulationEngine.h src/simulation/SimulationEngine.cpp
    src/investigation/Investigation.h src/investigation/Investigation.cpp
    src/persistence/ScenarioRepository.h src/persistence/ScenarioRepository.cpp
    src/geodata/WkbReader.h         src/geodata/WkbReader.cpp
    src/geodata/GeoPackage.h        src/geodata/GeoPackage.cpp
    src/geodata/MapImportSettings.h src/geodata/MapImportSettings.cpp
    src/geodata/MapImporter.h       src/geodata/MapImporter.cpp
)
set_target_properties(dr_core PROPERTIES AUTOMOC ON)
target_include_directories(dr_core PUBLIC src)
target_link_libraries(dr_core PUBLIC Qt6::Core Qt6::Concurrent Qt6::Sql)
if(MSVC)
    target_compile_options(dr_core PUBLIC /W4 /permissive-)
else()
    target_compile_options(dr_core PUBLIC -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Basic functional checks of the simulation core (no GUI needed).
# ---------------------------------------------------------------------------
enable_testing()
qt_add_executable(dr_core_tests tests/core_tests.cpp)
set_target_properties(dr_core_tests PROPERTIES WIN32_EXECUTABLE OFF)
target_link_libraries(dr_core_tests PRIVATE dr_core)
add_test(NAME core_tests COMMAND dr_core_tests)

# ---------------------------------------------------------------------------
# Presentation layer: QML + Qt Quick 3D application.
# ---------------------------------------------------------------------------
option(DR_BUILD_APP "Build the Qt Quick 3D application" ON)
if(DR_BUILD_APP)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Gui Qml Quick QuickControls2 Quick3D)

    qt_add_executable(DeadReckoning WIN32 src/main.cpp)
    set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

    qt_add_qml_module(DeadReckoning
        URI DeadReckoning
        VERSION 1.0
        SOURCES
            src/controllers/MapListModel.h        src/controllers/MapListModel.cpp
            src/controllers/CityScenery.h         src/controllers/CityScenery.cpp
            src/controllers/EntityPresenter.h     src/controllers/EntityPresenter.cpp
            src/controllers/SimulationController.h src/controllers/SimulationController.cpp
            src/controllers/MapImportController.h src/controllers/MapImportController.cpp
            src/rendering/MeshBuilder.h           src/rendering/MeshBuilder.cpp
            src/rendering/FootprintGeometry.h     src/rendering/FootprintGeometry.cpp
            src/rendering/RoadGeometry.h          src/rendering/RoadGeometry.cpp
        QML_FILES
            qml/Main.qml
            qml/Theme.qml
            qml/city/CityScene.qml
            qml/city/OrbitRig.qml
            qml/city/BuildingNode.qml
            qml/city/RoadNode.qml
            qml/city/VehicleNode.qml
            qml/city/FireEngineModel.qml
            qml/city/AmbulanceModel.qml
            qml/city/RepairTruckModel.qml
            qml/city/RouteLine.qml
            qml/city/FireEffect.qml
            qml/city/AccidentEffect.qml
            qml/city/FailureEffect.qml
            qml/city/Scenery.qml
            qml/city/SelectionMarker.qml
            qml/components/GlassPanel.qml
            qml/components/PanelTitle.qml
            qml/components/DrButton.qml
            qml/components/MapMarker.qml
            qml/components/Toast.qml
            qml/panels/TopBar.qml
            qml/panels/IncidentPanel.qml
            qml/panels/EntityPanel.qml
            qml/panels/HistoryPanel.qml
            qml/panels/ImportDialog.qml
            qml/components/DrComboBox.qml
            qml/components/DrCheck.qml
            qml/components/DrField.qml
        RESOURCES
            assets/textures/facade_residential.png
            assets/textures/facade_residential_glow.png
            assets/textures/facade_office.png
            assets/textures/facade_office_glow.png
            assets/textures/facade_commercial.png
            assets/textures/facade_commercial_glow.png
            assets/textures/facade_civic.png
            assets/textures/facade_civic_glow.png
            assets/textures/roof.png
            assets/textures/road.png
            assets/textures/crosswalk.png
            assets/textures/sidewalk.png
            assets/textures/grass.png
            assets/textures/water.png
            assets/effects/flame.png
            assets/effects/flame_ramp.png
            assets/effects/smoke.png
            assets/effects/spark.png
    )

    # The generated QML type registration includes the controller headers by file name.
    target_include_directories(DeadReckoning PRIVATE src/controllers src/rendering)
    target_link_libraries(DeadReckoning PRIVATE
        dr_core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Quick3D)
endif()
