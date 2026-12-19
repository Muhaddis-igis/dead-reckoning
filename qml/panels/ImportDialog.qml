import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import DeadReckoning

// Custom map import: pick the layers of a GeoPackage, say which attribute
// fields and values describe each building's role (e.g. amenity = hospital),
// choose which road classes vehicles can drive on, then build the 3D city.
Popup {
    id: dlg

    required property SimulationController controller
    readonly property MapImportController imp: controller.mapImport

    property var info: ({})          // result of inspect()
    property var s: ({})             // settings being edited
    property var reference: ({})     // default reference point {x, y, text, geographic}
    property var buildingValues: []  // [{field, value, count, role}]
    property var roadValues: []      // [{value, count}]
    property var report: ({})        // import result
    property int step: 0             // 0 layers, 1 buildings, 2 roads, 3 result
    property string error: ""
    readonly property var roleOptions: imp.roleOptions()

    modal: true
    focus: true
    closePolicy: imp.busy ? Popup.NoAutoClose : Popup.CloseOnEscape
    anchors.centerIn: Overlay.overlay
    width: Math.min(1040, parent ? parent.width - 80 : 1040)
    height: Math.min(700, parent ? parent.height - 80 : 700)
    padding: 20

    Overlay.modal: Rectangle { color: Qt.rgba(0.02, 0.04, 0.08, 0.6) }
    background: Rectangle {
        radius: 12
        color: Theme.panelSolid
        border.color: Theme.line
        Rectangle {
            anchors.top: parent.top
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width - 24; height: 2
            color: Theme.cyan
        }
    }

    // --- helpers ----------------------------------------------------------------------
    function openFile(url) {
        const r = imp.inspect(url)
        if (!r.ok) {
            controller.errorOccurred(r.error)
            return
        }
        info = r
        s = r.settings
        reference = r.reference
        report = ({})
        error = ""
        step = 0
        reloadBuildingValues()
        reloadRoadValues()
        open()
    }
    function layerInfo(name) {
        for (const l of (info.layers || [])) if (l.name === name) return l
        return null
    }
    function layersWhere(key) {
        return (info.layers || []).filter(l => l[key]).map(l => l.name)
    }
    function fieldsOf(name) {
        const l = layerInfo(name)
        return l ? l.fields : []
    }
    function edit(changes) { s = Object.assign({}, s, changes) }

    function setLayers(buildingLayer, roadLayer) {
        const m = imp.suggestFor(info.path, buildingLayer, roadLayer)
        if (m.error) { error = m.error; return }
        reference = m.reference || ({})
        delete m.reference
        s = Object.assign(m, { customReference: s.customReference, refX: s.refX, refY: s.refY,
                               maxBuildings: s.maxBuildings, maxRoads: s.maxRoads })
        reloadBuildingValues()
        reloadRoadValues()
    }
    function reloadBuildingValues() {
        const rows = []
        for (const f of (s.typeFields || []))
            for (const v of imp.fieldValues(info.path, s.buildingLayer, f))
                rows.push({ field: f, value: v.value, count: v.count,
                            role: s.valueRoles[f + "=" + v.value] || "Default" })
        buildingValues = rows
    }
    function reloadRoadValues() {
        roadValues = s.roadClassField ? imp.fieldValues(info.path, s.roadLayer, s.roadClassField) : []
    }
    function setRole(field, value, role) {
        const r = Object.assign({}, s.valueRoles)
        if (role === "Default") delete r[field + "=" + value]
        else r[field + "=" + value] = role
        edit({ valueRoles: r })
    }
    function toggleTypeField(field, on) {
        let list = (s.typeFields || []).filter(f => f !== field)
        if (on) list.push(field)
        edit({ typeFields: list })
        reloadBuildingValues()
    }
    function setRoadIncluded(value, include) {
        let list = (s.excludedRoadClasses || []).filter(v => v !== value)
        if (!include) list.push(value)
        edit({ excludedRoadClasses: list })
    }
    // Feature counts per role from the value table (a feature can match two fields).
    function roleTotals() {
        const t = {}
        for (const row of buildingValues) {
            const role = s.valueRoles[row.field + "=" + row.value]
            if (role) t[role] = (t[role] || 0) + row.count
        }
        return t
    }
    function roleLabel(key) {
        for (const o of roleOptions) if (o.key === key) return o.label
        return key
    }
    function startImport() {
        error = ""
        imp.start(s)
    }

    Connections {
        target: dlg.imp
        function onFinished(ok, message, rep) {
            if (!dlg.visible) return
            if (ok) { dlg.report = rep; dlg.step = 3 }
            else dlg.error = message
        }
    }

    // --- layout -------------------------------------------------------------------------
    component Label: Text {
        color: Theme.steel
        font.family: Theme.font
        font.pixelSize: 12
    }
    component Note: Text {
        color: Theme.steel
        font.family: Theme.font
        font.pixelSize: 11
        wrapMode: Text.WordWrap
    }
    component FieldChooser: DrComboBox {
        id: chooser
        property string sourceLayer
        property string value
        signal picked(string field)
        readonly property var choices: ["(none)"].concat(dlg.fieldsOf(sourceLayer))
        model: choices
        currentIndex: Math.max(0, choices.indexOf(value))
        onActivated: (i) => picked(i === 0 ? "" : choices[i])
    }

    contentItem: ColumnLayout {
        spacing: 12

        // Title
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            PanelTitle { text: "Custom map"; accent: Theme.cyan }
            Text {
                text: dlg.info.fileName || ""
                color: Theme.mist
                font.family: Theme.font; font.pixelSize: 16; font.weight: Font.DemiBold
            }
            Item { Layout.fillWidth: true }
            Text {
                text: dlg.layerInfo(dlg.s.buildingLayer) ? dlg.layerInfo(dlg.s.buildingLayer).crs : ""
                color: Theme.steel
                font.family: Theme.mono; font.pixelSize: 11
            }
        }

        // Steps
        Row {
            spacing: 6
            Repeater {
                model: ["1  Layers & reference", "2  Building roles", "3  Roads", "4  Result"]
                delegate: DrButton {
                    required property int index
                    required property string modelData
                    text: modelData
                    width: 170
                    checkedLook: dlg.step === index
                    enabled: !dlg.imp.busy && (index < 3 ? dlg.step < 3 : dlg.step === 3)
                    onClicked: dlg.step = index
                }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: dlg.step

            // ---- 1: layers and reference point ---------------------------------------------
            GridLayout {
                columns: 2
                columnSpacing: 16
                rowSpacing: 10
                Layout.alignment: Qt.AlignTop

                Label { text: "Buildings layer (polygons)" }
                DrComboBox {
                    Layout.preferredWidth: 360
                    readonly property var names: dlg.layersWhere("polygonal")
                    model: names.map(n => n + "   \u00B7 " + dlg.layerInfo(n).count + " features")
                    currentIndex: names.indexOf(dlg.s.buildingLayer)
                    onActivated: (i) => dlg.setLayers(names[i], dlg.s.roadLayer)
                }
                Label { text: "Roads layer (lines)" }
                DrComboBox {
                    Layout.preferredWidth: 360
                    readonly property var names: dlg.layersWhere("linear")
                    model: names.map(n => n + "   \u00B7 " + dlg.layerInfo(n).count + " features")
                    currentIndex: names.indexOf(dlg.s.roadLayer)
                    onActivated: (i) => dlg.setLayers(dlg.s.buildingLayer, names[i])
                }

                Item { Layout.columnSpan: 2; implicitHeight: 6 }
                PanelTitle { Layout.columnSpan: 2; text: "Local coordinate system" }
                Note {
                    Layout.columnSpan: 2
                    Layout.preferredWidth: 760
                    text: "Map coordinates are converted to metres east and north of a reference point inside the area, "
                        + "which becomes the origin of the 3D city. Longitude/latitude data uses the WGS 84 length of a "
                        + "degree at the reference latitude; projected data (UTM and similar) is only shifted."
                }
                Label { text: "Reference point" }
                Column {
                    spacing: 6
                    DrCheck {
                        text: "Centre of the buildings layer" + (dlg.reference.text ? ":  " + dlg.reference.text : "")
                        checked: !dlg.s.customReference
                        onToggled: dlg.edit({ customReference: !checked,
                                              refX: dlg.s.refX || dlg.reference.x || 0,
                                              refY: dlg.s.refY || dlg.reference.y || 0 })
                    }
                    Row {
                        spacing: 8
                        enabled: dlg.s.customReference === true
                        opacity: enabled ? 1 : 0.5
                        Label { text: dlg.reference.geographic ? "Longitude" : "Easting"; anchors.verticalCenter: parent.verticalCenter }
                        DrField {
                            width: 150
                            text: String(dlg.s.refX !== undefined ? dlg.s.refX : "")
                            validator: DoubleValidator { notation: DoubleValidator.StandardNotation }
                            onEditingFinished: dlg.edit({ refX: Number(text) })
                        }
                        Label { text: dlg.reference.geographic ? "Latitude" : "Northing"; anchors.verticalCenter: parent.verticalCenter }
                        DrField {
                            width: 150
                            text: String(dlg.s.refY !== undefined ? dlg.s.refY : "")
                            validator: DoubleValidator { notation: DoubleValidator.StandardNotation }
                            onEditingFinished: dlg.edit({ refY: Number(text) })
                        }
                    }
                }

                Item { Layout.columnSpan: 2; implicitHeight: 6 }
                PanelTitle { Layout.columnSpan: 2; text: "Size limits" }
                Label { text: "Largest number of buildings / road sections" }
                Row {
                    spacing: 8
                    DrField {
                        width: 90
                        text: String(dlg.s.maxBuildings)
                        validator: IntValidator { bottom: 10; top: 20000 }
                        onEditingFinished: dlg.edit({ maxBuildings: Number(text) })
                    }
                    DrField {
                        width: 90
                        text: String(dlg.s.maxRoads)
                        validator: IntValidator { bottom: 10; top: 20000 }
                        onEditingFinished: dlg.edit({ maxRoads: Number(text) })
                    }
                    Note { width: 380; text: "Larger files keep the features closest to the reference point." }
                }
            }

            // ---- 2: building roles --------------------------------------------------------
            RowLayout {
                spacing: 20
                ColumnLayout {
                    Layout.preferredWidth: 300
                    Layout.fillHeight: true
                    spacing: 8
                    PanelTitle { text: "Fields that hold the type" }
                    Note { Layout.fillWidth: true; text: "Tick the attribute fields that say what a building is, e.g. amenity, building, power." }
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 170
                        clip: true
                        Flow {
                            width: 290
                            spacing: 4
                            Repeater {
                                model: dlg.fieldsOf(dlg.s.buildingLayer)
                                delegate: DrCheck {
                                    required property string modelData
                                    text: modelData
                                    width: 140
                                    checked: (dlg.s.typeFields || []).indexOf(modelData) >= 0
                                    onToggled: dlg.toggleTypeField(modelData, checked)
                                }
                            }
                        }
                    }
                    PanelTitle { text: "Other attributes" }
                    GridLayout {
                        columns: 2
                        columnSpacing: 10
                        rowSpacing: 6
                        Label { text: "Name" }
                        FieldChooser { Layout.fillWidth: true; sourceLayer: dlg.s.buildingLayer || ""; value: dlg.s.nameField || ""; onPicked: (f) => dlg.edit({ nameField: f }) }
                        Label { text: "Floors" }
                        FieldChooser { Layout.fillWidth: true; sourceLayer: dlg.s.buildingLayer || ""; value: dlg.s.floorsField || ""; onPicked: (f) => dlg.edit({ floorsField: f }) }
                        Label { text: "Height (m)" }
                        FieldChooser { Layout.fillWidth: true; sourceLayer: dlg.s.buildingLayer || ""; value: dlg.s.heightField || ""; onPicked: (f) => dlg.edit({ heightField: f }) }
                        Label { text: "Unmapped" }
                        DrComboBox {
                            Layout.fillWidth: true
                            readonly property var keys: ["Residential", "Commercial", "Office", "Exclude"]
                            model: keys.map(k => dlg.roleLabel(k))
                            currentIndex: Math.max(0, keys.indexOf(dlg.s.defaultRole))
                            onActivated: (i) => dlg.edit({ defaultRole: keys[i] })
                        }
                    }
                    Item { Layout.fillHeight: true }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 6
                    PanelTitle { text: "Values and simulation roles" }
                    Note {
                        Layout.fillWidth: true
                        text: "Fire stations get two fire trucks each, hospitals two ambulances, repair depots two repair crews. "
                            + "Utilities can suffer infrastructure failures. When a feature matches several values, "
                            + "stations and utilities win over generic types."
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "FIELD = VALUE"; Layout.fillWidth: true; font.pixelSize: 10; font.letterSpacing: 1 }
                        Label { text: "FEATURES"; Layout.preferredWidth: 70; font.pixelSize: 10; font.letterSpacing: 1 }
                        Label { text: "ROLE"; Layout.preferredWidth: 210; font.pixelSize: 10; font.letterSpacing: 1 }
                    }
                    ListView {
                        id: valueList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 2
                        model: dlg.buildingValues
                        ScrollBar.vertical: ScrollBar {}
                        delegate: Rectangle {
                            required property var modelData
                            width: valueList.width - 12
                            height: 32
                            radius: 4
                            color: roleBox.currentIndex > 0 ? Qt.rgba(0.125, 0.72, 0.835, 0.08) : "transparent"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                Text {
                                    Layout.fillWidth: true
                                    text: "<font color='" + Theme.steel + "'>" + modelData.field + " =</font> " + modelData.value
                                    textFormat: Text.StyledText
                                    color: Theme.mist
                                    font.family: Theme.font; font.pixelSize: 12
                                    elide: Text.ElideRight
                                }
                                Text {
                                    Layout.preferredWidth: 70
                                    text: modelData.count
                                    color: Theme.steel
                                    font.family: Theme.mono; font.pixelSize: 12
                                }
                                DrComboBox {
                                    id: roleBox
                                    Layout.preferredWidth: 210
                                    model: dlg.roleOptions
                                    textRole: "label"
                                    currentIndex: Math.max(0, dlg.roleOptions.findIndex(o => o.key === modelData.role))
                                    onActivated: (i) => dlg.setRole(modelData.field, modelData.value, dlg.roleOptions[i].key)
                                }
                            }
                        }
                        Text {
                            anchors.centerIn: parent
                            visible: dlg.buildingValues.length === 0
                            text: "Tick a field on the left to list its values."
                            color: Theme.steel
                            font.family: Theme.font; font.pixelSize: 12
                        }
                    }
                }
            }

            // ---- 3: roads -------------------------------------------------------------------
            RowLayout {
                spacing: 20
                ColumnLayout {
                    Layout.preferredWidth: 300
                    Layout.alignment: Qt.AlignTop
                    spacing: 8
                    PanelTitle { text: "Road attributes" }
                    GridLayout {
                        columns: 2
                        columnSpacing: 10
                        rowSpacing: 6
                        Label { text: "Name" }
                        FieldChooser { Layout.fillWidth: true; sourceLayer: dlg.s.roadLayer || ""; value: dlg.s.roadNameField || ""; onPicked: (f) => dlg.edit({ roadNameField: f }) }
                        Label { text: "Road class" }
                        FieldChooser {
                            Layout.fillWidth: true; sourceLayer: dlg.s.roadLayer || ""; value: dlg.s.roadClassField || ""
                            onPicked: (f) => { dlg.edit({ roadClassField: f, excludedRoadClasses: [] }); dlg.reloadRoadValues() }
                        }
                        Label { text: "Lanes" }
                        FieldChooser { Layout.fillWidth: true; sourceLayer: dlg.s.roadLayer || ""; value: dlg.s.lanesField || ""; onPicked: (f) => dlg.edit({ lanesField: f }) }
                    }
                    Note {
                        Layout.fillWidth: true
                        text: "Road ends that stop within 3 m of another road are joined to it. Only the largest "
                            + "connected street network is kept, so every unit can reach every road. Roads are cut "
                            + "120 m beyond the outermost buildings."
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 6
                    PanelTitle { text: "Road classes vehicles can drive on" }
                    ListView {
                        id: roadList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: dlg.roadValues
                        ScrollBar.vertical: ScrollBar {}
                        delegate: RowLayout {
                            required property var modelData
                            width: roadList.width - 12
                            height: 28
                            DrCheck {
                                Layout.fillWidth: true
                                text: modelData.value
                                checked: (dlg.s.excludedRoadClasses || []).indexOf(modelData.value) < 0
                                onToggled: dlg.setRoadIncluded(modelData.value, checked)
                            }
                            Text {
                                text: modelData.count + " lines"
                                color: Theme.steel
                                font.family: Theme.mono; font.pixelSize: 12
                            }
                        }
                        Text {
                            anchors.centerIn: parent
                            visible: dlg.roadValues.length === 0
                            text: "No road class field chosen: every line is a drivable road."
                            color: Theme.steel
                            font.family: Theme.font; font.pixelSize: 12
                        }
                    }
                }
            }

            // ---- 4: result ------------------------------------------------------------------
            ColumnLayout {
                spacing: 10
                Layout.alignment: Qt.AlignTop
                Text {
                    Layout.fillWidth: true
                    text: dlg.report.summary || ""
                    color: Theme.mist
                    font.family: Theme.font; font.pixelSize: 14
                    wrapMode: Text.WordWrap
                }
                Note { Layout.fillWidth: true; text: "Coordinate system: " + (dlg.report.crs || "") + "     Reference point: " + (dlg.report.reference || "") }
                PanelTitle { text: "Buildings by role" }
                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: dlg.report.roles || []
                        delegate: Rectangle {
                            required property var modelData
                            width: chip.implicitWidth + 20; height: 28; radius: 14
                            color: Theme.deepBlue
                            Text {
                                id: chip
                                anchors.centerIn: parent
                                text: modelData.role + "  " + modelData.count
                                color: Theme.mist
                                font.family: Theme.font; font.pixelSize: 12
                            }
                        }
                    }
                }
                PanelTitle { text: "Notes"; visible: (dlg.report.notes || []).length > 0; accent: Theme.orange }
                Repeater {
                    model: dlg.report.notes || []
                    delegate: Text {
                        required property string modelData
                        Layout.fillWidth: true
                        text: "\u2022  " + modelData
                        color: Theme.mist
                        font.family: Theme.font; font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        // Footer
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
                font.family: Theme.font; font.pixelSize: 12
                color: dlg.error ? Theme.danger : Theme.steel
                text: {
                    if (dlg.error) return dlg.error
                    if (dlg.imp.busy) return "Reading features, cleaning geometry and building the street network\u2026"
                    if (dlg.step === 3) return "The imported city replaces the current scenario. Save it to keep it."
                    const t = dlg.roleTotals()
                    const parts = []
                    for (const k of ["FireStation", "Hospital", "Depot", "PowerUtility", "WaterUtility", "TelecomUtility"])
                        parts.push(dlg.roleLabel(k) + ": " + (t[k] || 0))
                    let text = "Mapped features \u2014 " + parts.join(" \u00B7 ")
                    if (!t.FireStation) text += ".  No fire station: trucks start at a staging point."
                    return text
                }
            }
            BusyIndicator { running: dlg.imp.busy; visible: running; implicitWidth: 30; implicitHeight: 30 }
            DrButton {
                text: dlg.step === 3 ? "Close" : "Cancel"
                enabled: !dlg.imp.busy
                Layout.preferredWidth: 90
                onClicked: dlg.close()
            }
            DrButton {
                visible: dlg.step < 2
                text: "Next"
                Layout.preferredWidth: 90
                onClicked: dlg.step++
            }
            DrButton {
                visible: dlg.step < 3
                text: "Build 3D city"
                style: "primary"
                enabled: !dlg.imp.busy && !!dlg.s.buildingLayer && !!dlg.s.roadLayer
                Layout.preferredWidth: 140
                onClicked: dlg.startImport()
            }
            DrButton {
                visible: dlg.step === 3
                text: "Start simulating"
                style: "accent"
                Layout.preferredWidth: 150
                onClicked: dlg.close()
            }
        }
    }
}
