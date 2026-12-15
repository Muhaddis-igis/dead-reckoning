import QtQuick
import QtQuick3D
import QtQuick3D.Particles3D
import DeadReckoning

// Infrastructure failure warning.
//  mode "utility": rotating amber beacon, sparks and the outage radius on the ground.
//  mode "road":    cracked, closed road section with cones and a flashing beacon.
Node {
    id: fx

    property bool active: false
    property string mode: "utility"
    property real radius: 200     // outage radius (utility)
    property real groundY: 0      // offset from this node down to street level
    property real roadWidth: 26   // (road)

    property real pulse: 0
    SequentialAnimation on pulse {
        running: fx.active
        loops: Animation.Infinite
        NumberAnimation { to: 1; duration: 450; easing.type: Easing.InOutSine }
        NumberAnimation { to: 0; duration: 450; easing.type: Easing.InOutSine }
    }

    // Beacon: two amber cones tip to tip, spinning.
    Node {
        y: fx.mode === "utility" ? 22 : 16
        NumberAnimation on eulerRotation.y {
            running: fx.active
            from: 0; to: 360; duration: 1600; loops: Animation.Infinite
        }
        Model {
            source: "#Cone"
            scale: Qt.vector3d(0.12, 0.1, 0.12)
            materials: PrincipledMaterial { baseColor: "#ffb020"; emissiveFactor: Qt.vector3d(2.2 * fx.pulse + 0.4, 1.3 * fx.pulse + 0.2, 0) }
        }
        Model {
            source: "#Cone"
            y: -10
            eulerRotation.x: 180
            scale: Qt.vector3d(0.12, 0.1, 0.12)
            materials: PrincipledMaterial { baseColor: "#ffb020"; emissiveFactor: Qt.vector3d(2.2 * fx.pulse + 0.4, 1.3 * fx.pulse + 0.2, 0) }
        }
    }
    PointLight {
        y: 26
        color: fx.mode === "utility" ? "#c89bff" : "#ffb020"
        brightness: fx.active ? 0.5 + 1.3 * fx.pulse : 0
        linearFade: 0.008
        quadraticFade: 0.0003
    }

    // Outage area of the utility: translucent disc and a pulsing rim.
    Node {
        visible: fx.mode === "utility"
        y: fx.groundY + 2.6
        Model {
            source: "#Cylinder"
            scale: Qt.vector3d(fx.radius / 50, 0.01, fx.radius / 50)
            materials: PrincipledMaterial {
                baseColor: Qt.rgba(0.69, 0.49, 0.94, 0.10 + 0.08 * fx.pulse)
                emissiveFactor: Qt.vector3d(0.25, 0.12, 0.45)
                alphaMode: PrincipledMaterial.Blend
                cullMode: Material.NoCulling
                lighting: PrincipledMaterial.NoLighting
                depthDrawMode: Material.NeverDepthDraw
            }
        }
    }

    // Sparks from the failed equipment.
    ParticleSystem3D {
        visible: fx.mode === "utility"
        running: fx.active && fx.mode === "utility"
        SpriteParticle3D {
            id: spark
            sprite: Texture { source: Theme.effect("spark.png") }
            maxAmount: 150
            color: "#e6d6ff"
            fadeOutDuration: 300
            billboard: true
            blendMode: SpriteParticle3D.Screen
        }
        ParticleEmitter3D {
            particle: spark
            emitRate: 40
            lifeSpan: 700
            particleScale: 0.3
            velocity: VectorDirection3D { direction: Qt.vector3d(0, 40, 0); directionVariation: Qt.vector3d(40, 25, 40) }
        }
        Gravity3D { direction: Qt.vector3d(0, -1, 0); magnitude: 90 }
    }

    // Road damage: dark broken patch and traffic cones.
    Node {
        visible: fx.mode === "road"
        Model {
            source: "#Cube"
            y: 1.2
            eulerRotation.y: 12
            scale: Qt.vector3d(0.42, 0.012, fx.roadWidth * 0.7 / 100)
            materials: PrincipledMaterial { baseColor: "#1a1714"; roughness: 1.0 }
        }
        Repeater3D {
            model: 5
            delegate: Model {
                required property int index
                source: "#Cone"
                x: -28 + index * 14
                z: (index % 2 ? -1 : 1) * fx.roadWidth * 0.28
                y: 1
                scale: Qt.vector3d(0.045, 0.06, 0.045)
                materials: PrincipledMaterial { baseColor: "#ff7a1a"; emissiveFactor: Qt.vector3d(0.35, 0.12, 0) }
            }
        }
    }
}
