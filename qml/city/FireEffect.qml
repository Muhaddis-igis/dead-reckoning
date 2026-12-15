import QtQuick
import QtQuick3D
import QtQuick3D.Particles3D
import DeadReckoning

// Flames, embers and smoke for a building that is On Fire (or only smoke for
// a Fire Damaged building). Driven by the building's condition in the model.
Node {
    id: fx

    property bool active: false
    property bool smokeOnly: false
    property real width: 80
    property real depth: 80
    property int severity: 2

    readonly property bool flames: active && !smokeOnly

    // Warm flickering light so the fire lights up the street and neighbours.
    PointLight {
        visible: fx.flames
        y: 30
        color: "#ff8a3a"
        brightness: fx.flames ? (0.9 + 0.35 * fx.severity) * lightLevel.v : 0
        constantFade: 1.0
        linearFade: 0.004
        quadraticFade: 0.00012
        castsShadow: false
        QtObject {
            id: lightLevel
            property real v: 1
            SequentialAnimation on v {
                running: fx.flames
                loops: Animation.Infinite
                NumberAnimation { to: 0.7; duration: 130 }
                NumberAnimation { to: 1.1; duration: 170 }
                NumberAnimation { to: 0.85; duration: 110 }
                NumberAnimation { to: 1.0; duration: 150 }
            }
        }
    }

    ParticleSystem3D {
        id: system
        running: fx.visible

        SpriteParticle3D {
            id: flame
            // White teardrop sprite, tinted yellow -> orange -> red over its life.
            sprite: Texture { source: Theme.effect("flame.png") }
            colorTable: Texture { source: Theme.effect("flame_ramp.png") }
            maxAmount: 900
            color: Qt.rgba(1, 1, 1, 0.8)
            colorVariation: Qt.vector4d(0, 0.1, 0.1, 0.1)
            unifiedColorVariation: true
            fadeInDuration: 80
            fadeOutDuration: 300
            billboard: true
            // Normal alpha blending keeps the orange/red hues; additive
            // blending saturated the overlapping flames to white.
            blendMode: SpriteParticle3D.SourceOver
        }
        // Wide base of the fire across the roof.
        ParticleEmitter3D {
            particle: flame
            enabled: fx.flames
            shape: ParticleShape3D { type: ParticleShape3D.Cube; extents: Qt.vector3d(fx.width * 0.34, 1, fx.depth * 0.34) }
            emitRate: 70 + 40 * fx.severity
            lifeSpan: 700
            lifeSpanVariation: 250
            particleScale: 3.2 + 0.6 * fx.severity
            particleEndScale: 1.2
            particleScaleVariation: 0.8
            velocity: VectorDirection3D {
                direction: Qt.vector3d(0, 30 + 8 * fx.severity, 0)
                directionVariation: Qt.vector3d(5, 10, 5)
            }
        }
        // Taller tongues near the middle.
        ParticleEmitter3D {
            particle: flame
            enabled: fx.flames
            shape: ParticleShape3D { type: ParticleShape3D.Sphere; extents: Qt.vector3d(fx.width * 0.15, 1, fx.depth * 0.15) }
            emitRate: 25 + 15 * fx.severity
            lifeSpan: 1100
            lifeSpanVariation: 200
            particleScale: 4.5 + 0.8 * fx.severity
            particleEndScale: 1.0
            velocity: VectorDirection3D {
                direction: Qt.vector3d(0, 42 + 10 * fx.severity, 0)
                directionVariation: Qt.vector3d(4, 10, 4)
            }
        }

        SpriteParticle3D {
            id: ember
            sprite: Texture { source: Theme.effect("spark.png") }
            maxAmount: 200
            color: "#ffffff"
            fadeOutDuration: 600
            billboard: true
            blendMode: SpriteParticle3D.Screen
        }
        ParticleEmitter3D {
            particle: ember
            enabled: fx.flames
            shape: ParticleShape3D { type: ParticleShape3D.Cube; extents: Qt.vector3d(fx.width * 0.35, 2, fx.depth * 0.35) }
            emitRate: 8 * fx.severity
            lifeSpan: 1800
            particleScale: 0.25
            velocity: VectorDirection3D {
                direction: Qt.vector3d(0, 55, 0)
                directionVariation: Qt.vector3d(25, 20, 25)
            }
        }

        SpriteParticle3D {
            id: smoke
            sprite: Texture { source: Theme.effect("smoke.png") }
            maxAmount: 500
            color: Qt.rgba(1, 1, 1, fx.smokeOnly ? 0.35 : 0.7)
            colorVariation: Qt.vector4d(0.1, 0.1, 0.1, 0.1)
            unifiedColorVariation: true
            fadeInDuration: 500
            fadeOutDuration: 1800
            billboard: true
            blendMode: SpriteParticle3D.SourceOver
        }
        ParticleEmitter3D {
            particle: smoke
            enabled: fx.active || fx.smokeOnly
            y: 14
            shape: ParticleShape3D { type: ParticleShape3D.Cube; extents: Qt.vector3d(fx.width * 0.3, 4, fx.depth * 0.3) }
            emitRate: fx.smokeOnly ? 6 : 14 + 6 * fx.severity
            lifeSpan: 5200
            lifeSpanVariation: 1200
            particleScale: 2.2
            particleEndScale: 7 + 1.5 * fx.severity
            particleRotationVariation: Qt.vector3d(0, 0, 180)
            particleRotationVelocityVariation: Qt.vector3d(0, 0, 20)
            velocity: VectorDirection3D {
                direction: Qt.vector3d(4, 26, 2)
                directionVariation: Qt.vector3d(6, 6, 6)
            }
        }
        // Light wind pushing the smoke east.
        Gravity3D {
            particles: [smoke, ember]
            direction: Qt.vector3d(1, 0, 0.35)
            magnitude: 6
        }
    }
}
