pragma Singleton
import QtQuick

// Visual identity: "Cinematic Geospatial Command".
QtObject {
    readonly property color navy: "#101B2B"      // midnight navy: backgrounds
    readonly property color deepBlue: "#233C55"  // panels, borders
    readonly property color cyan: "#20B8D5"      // GIS cyan: spatial data, selection
    readonly property color orange: "#F07832"    // fire orange: incidents, action
    readonly property color mist: "#E8EDF2"      // text
    readonly property color steel: "#65758A"     // secondary text

    readonly property color danger: "#E5484D"
    readonly property color ok: "#3DD68C"
    readonly property color failure: "#B07CF0"
    readonly property color info: "#5AA9FF"
    readonly property color panel: Qt.rgba(0.063, 0.106, 0.169, 0.88)
    readonly property color panelSolid: "#14213A"
    readonly property color line: Qt.rgba(0.137, 0.235, 0.333, 0.9)

    readonly property string font: "Segoe UI"
    readonly property string mono: "Consolas"

    readonly property string assetRoot: "qrc:/qt/qml/DeadReckoning/assets/"
    function texture(name) { return assetRoot + "textures/" + name }
    function effect(name) { return assetRoot + "effects/" + name }

    // Colour for an incident / event type key ("fire", "accident", "failure", ...).
    function typeColor(key) {
        switch (key) {
        case "fire": return danger
        case "accident": return orange
        case "failure": return failure
        case "dispatch": return info
        case "arrival": return cyan
        case "resolution": return ok
        case "return to base": return steel
        }
        return mist
    }
    function toneColor(tone) {
        switch (tone) {
        case "ok": return ok
        case "danger": return danger
        case "warning": return "#F2B33D"
        case "fire": return orange
        case "accident": return orange
        case "failure": return failure
        case "info": return info
        }
        return mist
    }
    function vehicleColor(cls) {
        switch (cls) {
        case "FireTruck": return "#D7262E"
        case "Ambulance": return "#F4F6F8"
        case "RepairCrew": return "#F2A23A"
        }
        return mist
    }
}
