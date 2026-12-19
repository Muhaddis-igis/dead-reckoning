import QtQuick
import QtQuick3D
import DeadReckoning

// One building of the C++ City model. All visual state comes from the
// model row (condition, incident, integrity); clicking any part of it picks
// `entityId`, which the controller resolves to the Building object.
Node {
    id: b

    property string entityId
    property string name
    property string buildingType
    property real w: 100
    property real d: 100
    property real h: 40
    property string condition: "Normal"
    property int integrity: 100
    property bool isUtility: false
    property string service
    property bool serviceOnline: true
    property real serviceRadius: 0
    property string incidentType
    property int severity: 0
    property int variant: 0
    property bool selected: false
    // Imported buildings: footprint polygon (x0, z0, x1, z1, ... around the node),
    // the size of a square that fits inside it, and the bounding-box centre offset.
    property var outline: []
    property real inner: Math.min(w, d)
    property real boxX: 0
    property real boxZ: 0
    readonly property bool shaped: outline.length >= 6
    // Room for roof equipment and flames: the whole roof, or the square inside a polygon.
    readonly property real dw: shaped ? inner : w
    readonly property real dd: shaped ? inner : d

    readonly property bool burning: condition === "On Fire"
    readonly property bool charred: condition === "Fire Damaged"
    readonly property bool failed: condition === "Failed"

    readonly property string facade: {
        switch (buildingType) {
        case "Residential": return "residential"
        case "Office": return "office"
        case "Commercial": return "commercial"
        }
        return "civic"
    }
    readonly property real tileW: facade === "commercial" ? 90 : (facade === "civic" ? 96 : 80)
    readonly property color tint: {
        if (charred) return "#4a4440"
        switch (buildingType) {
        case "Residential": return ["#d9d2c8", "#c9d3df", "#e2d6c4", "#cfd8d2"][variant]
        case "Office": return ["#a9c4e6", "#b8cce0", "#9fb8d8", "#c2d2e8"][variant]
        case "Commercial": return ["#cfe0dc", "#e6d2bf", "#d9d0e6", "#c8dcc8"][variant]
        case "Hospital": return "#f4f6f8"
        case "FireStation": return "#e06055"
        case "Utility": return "#c9c3a8"
        }
        return "#cccccc"
    }

    // Flicker used by the fire glow (driven only while burning).
    property real flicker: 0
    SequentialAnimation on flicker {
        running: b.burning
        loops: Animation.Infinite
        NumberAnimation { to: 1; duration: 180; easing.type: Easing.InOutSine }
        NumberAnimation { to: 0.45; duration: 140; easing.type: Easing.InOutSine }
        NumberAnimation { to: 0.85; duration: 210; easing.type: Easing.InOutSine }
        NumberAnimation { to: 0.3; duration: 160; easing.type: Easing.InOutSine }
    }

    // --- main body -------------------------------------------------------------
    Model {
        visible: !b.shaped
        source: "#Cube"
        pickable: true
        y: b.h / 2
        scale: Qt.vector3d((b.w - 6) / 100, b.h / 100, (b.d - 6) / 100)
        materials: PrincipledMaterial {
            baseColor: b.burning ? Qt.tint(b.tint, Qt.rgba(0.9, 0.25, 0.08, 0.55)) : b.tint
            baseColorMap: Texture {
                source: Theme.texture("facade_" + b.facade + ".png")
                scaleU: (b.w - 6) / b.tileW
                scaleV: b.h / 44
                tilingModeHorizontal: Texture.Repeat
                tilingModeVertical: Texture.Repeat
                generateMipmaps: true
                mipFilter: Texture.Linear
            }
            emissiveMap: Texture {
                source: Theme.texture("facade_" + b.facade + "_glow.png")
                scaleU: (b.w - 6) / b.tileW
                scaleV: b.h / 44
                tilingModeHorizontal: Texture.Repeat
                tilingModeVertical: Texture.Repeat
            }
            // Lit windows at night; a burning building glows orange, a failed
            // utility or a charred building goes dark.
            emissiveFactor: b.burning ? Qt.vector3d(1.6 + 1.4 * b.flicker, 0.55 + 0.4 * b.flicker, 0.12)
                          : (b.charred || b.failed) ? Qt.vector3d(0.02, 0.02, 0.02)
                          : Qt.vector3d(0.85, 0.85, 0.85)
            roughness: b.buildingType === "Office" ? 0.35 : 0.8
            metalness: b.buildingType === "Office" ? 0.25 : 0.0
        }
    }

    // --- polygon footprint (imported maps): walls and roof in one mesh --------
    Model {
        visible: b.shaped
        pickable: true
        geometry: FootprintGeometry { outline: b.outline; height: b.h; wallTile: b.tileW }
        materials: [
            PrincipledMaterial {
                baseColor: b.burning ? Qt.tint(b.tint, Qt.rgba(0.9, 0.25, 0.08, 0.55)) : b.tint
                baseColorMap: Texture {
                    source: Theme.texture("facade_" + b.facade + ".png")
                    tilingModeHorizontal: Texture.Repeat
                    tilingModeVertical: Texture.Repeat
                    generateMipmaps: true
                    mipFilter: Texture.Linear
                }
                emissiveMap: Texture {
                    source: Theme.texture("facade_" + b.facade + "_glow.png")
                    tilingModeHorizontal: Texture.Repeat
                    tilingModeVertical: Texture.Repeat
                }
                emissiveFactor: b.burning ? Qt.vector3d(1.6 + 1.4 * b.flicker, 0.55 + 0.4 * b.flicker, 0.12)
                              : (b.charred || b.failed) ? Qt.vector3d(0.02, 0.02, 0.02)
                              : Qt.vector3d(0.85, 0.85, 0.85)
                roughness: b.buildingType === "Office" ? 0.35 : 0.8
                metalness: b.buildingType === "Office" ? 0.25 : 0.0
            },
            PrincipledMaterial {
                baseColor: b.charred ? "#2a2624" : (b.buildingType === "Hospital" ? "#dfe4ea" : "#7c8592")
                baseColorMap: Texture {
                    source: Theme.texture("roof.png")
                    tilingModeHorizontal: Texture.Repeat
                    tilingModeVertical: Texture.Repeat
                }
                roughness: 0.95
            }
        ]
    }

    // --- roof slab with a slight overhang (reads as a parapet) -----------------
    Model {
        visible: !b.shaped
        source: "#Cube"
        pickable: true
        y: b.h + 1.5
        scale: Qt.vector3d((b.w - 3) / 100, 0.03, (b.d - 3) / 100)
        materials: PrincipledMaterial {
            baseColor: b.charred ? "#2a2624" : (b.buildingType === "Hospital" ? "#dfe4ea" : "#7c8592")
            baseColorMap: Texture {
                source: Theme.texture("roof.png")
                scaleU: b.w / 60
                scaleV: b.d / 60
                tilingModeHorizontal: Texture.Repeat
                tilingModeVertical: Texture.Repeat
            }
            roughness: 0.95
        }
    }

    // --- rooftop details (vary by type and variant) -----------------------------
    component Box: Model {
        id: box
        property color color: "#8a93a0"
        property real sx: 10
        property real sy: 6
        property real sz: 10
        property real emissive: 0
        source: "#Cube"
        pickable: true
        scale: Qt.vector3d(sx / 100, sy / 100, sz / 100)
        materials: PrincipledMaterial {
            baseColor: box.color
            roughness: 0.7
            emissiveFactor: Qt.vector3d(box.emissive * box.color.r, box.emissive * box.color.g,
                                        box.emissive * box.color.b)
        }
    }

    // Air-conditioning units on most roofs.
    Repeater3D {
        model: b.isUtility || b.shaped ? 0 : 2 + b.variant % 2
        delegate: Box {
            required property int index
            sx: 10; sy: 6; sz: 8
            color: "#9aa3ae"
            x: -b.w * 0.28 + index * b.w * 0.17
            z: (b.variant % 2 ? -1 : 1) * b.d * 0.2
            y: b.h + 6
        }
    }

    // Residential: rooftop water tank.
    Model {
        visible: b.buildingType === "Residential" && !b.shaped
        source: "#Cylinder"
        pickable: true
        x: b.w * 0.25; z: -b.d * 0.18; y: b.h + 10
        scale: Qt.vector3d(0.12, 0.16, 0.12)
        materials: PrincipledMaterial { baseColor: "#6d5c4c"; roughness: 0.8 }
    }

    // Tall offices: antenna with a blinking aviation light.
    Node {
        visible: b.buildingType === "Office" && b.h > 70 && !b.shaped
        x: -b.w * 0.15; z: b.d * 0.1; y: b.h
        Model {
            source: "#Cylinder"; pickable: true
            y: 18; scale: Qt.vector3d(0.015, 0.36, 0.015)
            materials: PrincipledMaterial { baseColor: "#b9c2cc"; metalness: 0.6; roughness: 0.4 }
        }
        Model {
            source: "#Sphere"
            y: 37; scale: Qt.vector3d(0.035, 0.035, 0.035)
            materials: PrincipledMaterial {
                baseColor: "#ff2020"
                emissiveFactor: Qt.vector3d(aviation.level * 4, 0, 0)
            }
            QtObject {
                id: aviation
                property real level: 0
                SequentialAnimation on level {
                    loops: Animation.Infinite
                    NumberAnimation { to: 1; duration: 120 }
                    PauseAnimation { duration: 300 }
                    NumberAnimation { to: 0; duration: 220 }
                    PauseAnimation { duration: 900 }
                }
            }
        }
    }

    // Hospital: red cross on the roof and a helipad ring.
    Node {
        visible: b.buildingType === "Hospital"
        y: b.h + 3.2
        Box { sx: 46; sy: 1; sz: 14; color: "#e11d2a"; emissive: 0.4 }
        Box { sx: 14; sy: 1; sz: 46; color: "#e11d2a"; emissive: 0.4 }
        Model {
            source: "#Cylinder"; pickable: true
            visible: !b.shaped
            x: b.w * 0.3
            scale: Qt.vector3d(0.42, 0.01, 0.42)
            materials: PrincipledMaterial { baseColor: "#39414d"; roughness: 0.9 }
        }
    }

    // Fire station: three garage bays on the street side and a red band.
    Repeater3D {
        model: b.buildingType === "FireStation" && !b.shaped ? 3 : 0
        delegate: Box {
            required property int index
            sx: 26; sy: 18; sz: 2
            color: "#2b1d1d"
            emissive: 0.15
            x: -b.w * 0.3 + index * b.w * 0.3
            y: 9
            z: (b.d - 6) / 2 + 0.6
        }
    }

    // Commercial: glowing shop fronts along the long sides.
    Repeater3D {
        model: b.buildingType === "Commercial" && !b.shaped ? 2 : 0
        delegate: Box {
            required property int index
            sx: b.w - 10; sy: 7; sz: 1.5
            color: index === 0 ? "#ffd59a" : "#9fe8ff"
            emissive: b.charred ? 0 : 1.2
            y: 5
            z: (index === 0 ? 1 : -1) * ((b.d - 6) / 2 + 0.5)
        }
    }

    // Utilities: equipment that shows what the facility does.
    Node {
        visible: b.isUtility
        y: b.h + 3
        // Power: transformer blocks with insulators.
        Repeater3D {
            model: b.service === "Power" ? 3 : 0
            delegate: Node {
                required property int index
                x: -b.dw * 0.3 + index * b.dw * 0.3
                Box { sx: 22; sy: 14; sz: 18; y: 7; color: "#6f7782" }
                Model {
                    source: "#Cylinder"; pickable: true
                    y: 20; scale: Qt.vector3d(0.03, 0.14, 0.03)
                    materials: PrincipledMaterial { baseColor: "#c9b98a" }
                }
            }
        }
        // Water: two storage tanks.
        Repeater3D {
            model: b.service === "Water" ? 2 : 0
            delegate: Model {
                required property int index
                source: "#Cylinder"; pickable: true
                x: (index === 0 ? -1 : 1) * b.dw * 0.22
                y: 14
                scale: Qt.vector3d(0.34, 0.28, 0.34)
                materials: PrincipledMaterial { baseColor: "#8ba3b8"; metalness: 0.4; roughness: 0.45 }
            }
        }
        // Telecom: lattice mast with dishes.
        Node {
            visible: b.service === "Telecom"
            Model {
                source: "#Cylinder"; pickable: true
                y: 40; scale: Qt.vector3d(0.04, 0.8, 0.04)
                materials: PrincipledMaterial { baseColor: "#c0c7d0"; metalness: 0.7; roughness: 0.35 }
            }
            Model {
                source: "#Sphere"; pickable: true
                y: 58; z: 6; scale: Qt.vector3d(0.12, 0.12, 0.05)
                materials: PrincipledMaterial { baseColor: "#e8edf2" }
            }
            Model {
                source: "#Sphere"; pickable: true
                y: 46; x: 6; scale: Qt.vector3d(0.05, 0.1, 0.1)
                materials: PrincipledMaterial { baseColor: "#e8edf2" }
            }
        }
        // Yellow safety band round the roof edge (rectangular roofs only).
        Box { visible: !b.shaped; sx: b.w - 2; sy: 2; sz: 2; y: -0.5; z: (b.d - 2) / 2; color: "#f2c230"; emissive: 0.25 }
        Box { visible: !b.shaped; sx: b.w - 2; sy: 2; sz: 2; y: -0.5; z: -(b.d - 2) / 2; color: "#f2c230"; emissive: 0.25 }
        Box { visible: !b.shaped; sx: 2; sy: 2; sz: b.d - 2; y: -0.5; x: (b.w - 2) / 2; color: "#f2c230"; emissive: 0.25 }
        Box { visible: !b.shaped; sx: 2; sy: 2; sz: b.d - 2; y: -0.5; x: -(b.w - 2) / 2; color: "#f2c230"; emissive: 0.25 }
    }

    // --- incident effects bound to the model state ------------------------------
    FireEffect {
        active: b.burning
        smokeOnly: b.charred
        visible: b.burning || b.charred
        y: b.h + 3
        width: b.shaped ? Math.max(8, b.inner - 4) : b.w - 10
        depth: b.shaped ? Math.max(8, b.inner - 4) : b.d - 10
        severity: Math.max(1, b.severity)
    }

    FailureEffect {
        visible: b.failed
        active: b.failed
        mode: "utility"
        y: b.h + 4
        radius: b.serviceRadius
        groundY: -b.h - 4
    }

    SelectionMarker {
        visible: b.selected
        x: b.boxX
        z: b.boxZ
        sizeX: b.w
        sizeZ: b.d
        height: b.h + 6
    }
}
