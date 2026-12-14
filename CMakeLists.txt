cmake_minimum_required(VERSION 3.21)

project(DeadReckoning
    VERSION 1.0.0
    DESCRIPTION "Object-oriented urban incident simulation and reconstruction"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Concurrent Widgets)
qt_standard_project_setup()

# ---------------------------------------------------------------------------
# Business logic + data layer. Depends on QtCore only (no widgets), so the
# simulation can be compiled and tested without the GUI.
# ---------------------------------------------------------------------------
add_library(dr_core STATIC
    src/core/Types.h            src/core/Types.cpp
    src/core/Geometry.h
    src/core/SimTime.h          src/core/SimTime.cpp
    src/core/Exceptions.h
    src/core/OrderedLog.h
    src/core/CityEntity.h       src/core/CityEntity.cpp
    src/core/Building.h         src/core/Building.cpp
    src/core/UtilityFacility.h  src/core/UtilityFacility.cpp
    src/core/Road.h             src/core/Road.cpp
    src/core/Vehicle.h          src/core/Vehicle.cpp
    src/core/EmergencyVehicle.h src/core/EmergencyVehicle.cpp
    src/core/Incident.h         src/core/Incident.cpp
    src/core/City.h             src/core/City.cpp
    src/core/DefaultCity.cpp
    src/core/Event.h            src/core/Event.cpp
    src/core/IncidentEvents.h   src/core/IncidentEvents.cpp
    src/core/ResponseEvents.h   src/core/ResponseEvents.cpp
    src/core/EventLogger.h      src/core/EventLogger.cpp
    src/core/Investigation.h    src/core/Investigation.cpp
    src/core/SimulationEngine.h src/core/SimulationEngine.cpp
    src/data/ScenarioRepository.h src/data/ScenarioRepository.cpp
)
target_include_directories(dr_core PUBLIC src)
target_link_libraries(dr_core PUBLIC Qt6::Core Qt6::Concurrent)

if(MSVC)
    target_compile_options(dr_core PUBLIC /W4 /permissive-)
else()
    target_compile_options(dr_core PUBLIC -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Presentation layer: the Qt Widgets desktop application.
# ---------------------------------------------------------------------------
option(DR_BUILD_GUI "Build the Qt Widgets desktop application" ON)
if(DR_BUILD_GUI)
qt_add_executable(DeadReckoning WIN32
    src/main.cpp
    src/ui/Theme.h              src/ui/Theme.cpp
    src/ui/CityView.h           src/ui/CityView.cpp
    src/ui/IncidentPanel.h      src/ui/IncidentPanel.cpp
    src/ui/EntityInfoPanel.h    src/ui/EntityInfoPanel.cpp
    src/ui/EventHistoryPanel.h  src/ui/EventHistoryPanel.cpp
    src/ui/MainWindow.h         src/ui/MainWindow.cpp
)
target_link_libraries(DeadReckoning PRIVATE dr_core Qt6::Widgets)
endif()

# ---------------------------------------------------------------------------
# Basic functional checks of the simulation core (no GUI needed).
# ---------------------------------------------------------------------------
enable_testing()
qt_add_executable(dr_core_tests tests/core_tests.cpp)
set_target_properties(dr_core_tests PROPERTIES WIN32_EXECUTABLE OFF)
target_link_libraries(dr_core_tests PRIVATE dr_core)
add_test(NAME core_tests COMMAND dr_core_tests)
