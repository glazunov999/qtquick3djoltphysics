import QtQuick
import QtQuick.Controls
import QtQuick3D
import QtQuick3D.Helpers
import QtQuick3D.JoltPhysics
import Example

import ".."

Item {
    id: mainWindow

    anchors.fill: parent

    readonly property int nonMoving : 0
    readonly property int moving: 1
    readonly property int debris: 2
    readonly property int sensor: 3

    readonly property real waterHeight: 10
    readonly property var waterSurface: Qt.vector3d(0, waterHeight, 0)
    readonly property var waterNormal: Qt.vector3d(0, 1, 0)
    property var bodiesInWater: []

    PhysicsSystem {
        id: physicsSystem
        scene: viewport.scene
        running: AppSettings.playPhysics
        gravity: Qt.vector3d(0, -AppSettings.gravity, 0)
        numThreads: AppSettings.maxConcurrentJobs
        minimumTimestep: AppSettings.minimumTimestep
        maximumTimestep: AppSettings.maximumTimestep
        collisionSteps: AppSettings.collisionSteps
        objectLayerPairFilter: ExampleObjectLayerPairFilter {}
        broadPhaseLayer: ExampleBroadPhaseLayer {}
        objectVsBroadPhaseLayerFilter: ExampleObjectVsBroadPhaseLayerFilter {}
        contactListener: ExampleSensorContactListener {}
        settings: PhysicsSettings {
            numVelocitySteps: Math.round(AppSettings.numVelocitySteps)
            numPositionSteps: Math.round(AppSettings.numPositionSteps)
            baumgarte: AppSettings.baumgarte
            speculativeContactDistance: AppSettings.speculativeContactDistance
            penetrationSlop: AppSettings.penetrationSlop
            linearCastThreshold: AppSettings.linearCastThreshold
            minVelocityForRestitution: AppSettings.minVelocityForRestitution
            timeBeforeSleep: AppSettings.timeBeforeSleep
            pointVelocitySleepThreshold: AppSettings.pointVelocitySleepThreshold
            deterministicSimulation: AppSettings.deterministicSimulation
            constraintWarmStart: AppSettings.constraintWarmStart
            useBodyPairContactCache: AppSettings.useBodyPairContactCache
            useManifoldReduction: AppSettings.useManifoldReduction
            useLargeIslandSplitter: AppSettings.useLargeIslandSplitter
            allowSleeping: AppSettings.allowSleeping
            checkActiveEdges: AppSettings.checkActiveEdges
        }

        onFrameDone: (deltaTime) => applyWaterBuoyancy(deltaTime)
    }

    function applyWaterBuoyancy(deltaTime) {
        for (let i = 0; i < bodiesInWater.length; ++i) {
            const body = bodiesInWater[i]
            if (body !== null)
                body.applyBuoyancyImpulse(waterSurface, waterNormal, 1.1, 0.3, 0.05,
                                          Qt.vector3d(0, 0, 0), physicsSystem.gravity, deltaTime)
        }
    }

    SampleCameraController {
        camera: camera
        physicsSystem: physicsSystem
        speed: 0.1
        shiftSpeed: 0.3
    }

    View3D {
        id: viewport
        anchors.fill: parent

        environment: SceneEnvironment {
            clearColor: "#191970"
            backgroundMode: SceneEnvironment.Color
        }

        PerspectiveCamera {
            id: camera
            position: Qt.vector3d(10, 30, 50)
            clipFar: 50000
            clipNear: 1
            fieldOfView: 70

            Component.onCompleted: {
                camera.lookAt(Qt.vector3d(10, 10, 0))
            }
        }

        DirectionalLight {
            eulerRotation.x: -45
            eulerRotation.y: 45
            brightness: 1.5
            castsShadow: true
            shadowFactor: 75
            shadowMapQuality: Light.ShadowMapQualityVeryHigh
            pcfFactor: 0.01
            shadowBias: 0.1
        }

        Body {
            shape: BoxShape {
                extents: Qt.vector3d(200, 2, 200)
            }
            objectLayer: nonMoving
            motionType: Body.Static
            position: Qt.vector3d(0, -1, 0)
            Model {
                source: "#Cube"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: "white"
                    metalness: 0.5
                    roughness: 0.1
                }
                castsShadows: false
                receivesShadows: true
                scale: Qt.vector3d(2, 0.02, 2)
            }
        }

        Body {
            id: waterSensor
            shape: BoxShape {
                extents: Qt.vector3d(200, waterHeight, 200)
            }
            isSensor: true
            objectLayer: sensor
            motionType: Body.Static
            position: Qt.vector3d(0, waterHeight * 0.5, 0)
            onBodyEntered: (body) => {
                if (bodiesInWater.indexOf(body) < 0)
                    bodiesInWater.push(body)
            }
            onBodyExited: (body) => {
                const idx = bodiesInWater.indexOf(body)
                if (idx >= 0)
                    bodiesInWater.splice(idx, 1)
            }
        }

        Model {
            source: "#Rectangle"
            position: waterSurface
            eulerRotation: Qt.vector3d(-90, 0, 0)
            scale: Qt.vector3d(2, 2, 1)
            castsShadows: false
            receivesShadows: false
            materials: PrincipledMaterial {
                baseColor: Qt.rgba(0.15, 0.45, 0.85, 0.4)
                opacity: 0.4
                metalness: 0.0
                roughness: 0.2
                alphaMode: PrincipledMaterial.Blend
                cullMode: Material.NoCulling
            }
        }

        Body {
            id: scaledBox
            shape: BoxShape {
                extents: Qt.vector3d(2, 4, 5)
            }
            scale: Qt.vector3d(0.5, 0.6, -0.7)
            objectLayer: moving
            motionType: Body.Dynamic
            position: Qt.vector3d(-10, 20, 0)
            Model {
                source: "#Cube"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[scaledBox.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                    cullMode: Material.FrontFaceCulling
                }
                scale: Qt.vector3d(0.02, 0.04, 0.05)
            }
        }

        Body {
            id: boxBody
            shape: BoxShape {
                extents: Qt.vector3d(2, 4, 5)
            }
            objectLayer: moving
            motionType: Body.Dynamic
            position: Qt.vector3d(-7, 20, 0)
            Model {
                source: "#Cube"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[boxBody.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(0.02, 0.04, 0.05)
            }
        }

        Body {
            id: sphereBody
            shape: SphereShape {
                diameter: 4
            }
            objectLayer: moving
            motionType: Body.Dynamic
            position: Qt.vector3d(-3, 20, 0)
            Model {
                source: "#Sphere"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[sphereBody.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(0.04, 0.04, 0.04)
            }
        }

        Body {
            id: compoundBody
            shape: StaticCompoundShape {
                shapes: [
                    SphereShape {
                        diameter: 4
                        position: Qt.vector3d(2, 0, 0)
                    },
                    SphereShape {
                        diameter: 2
                        position: Qt.vector3d(-1, 0, 0)
                    }
                ]
            }
            objectLayer: moving
            motionType: Body.Dynamic
            position: Qt.vector3d(3, 20, 0)
            Model {
                source: "#Sphere"
                position: Qt.vector3d(2, 0, 0)
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[compoundBody.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(0.04, 0.04, 0.04)
            }
            Model {
                source: "#Sphere"
                position: Qt.vector3d(-1, 0, 0)
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[compoundBody.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(0.02, 0.02, 0.02)
            }
        }

        Body {
            id: hullBoxBody
            shape: BoxShape {
                extents: Qt.vector3d(3, 2, 1)
            }
            objectLayer: moving
            motionType: Body.Dynamic
            position: Qt.vector3d(18, 20, 0)
            Model {
                source: "#Cube"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[hullBoxBody.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(0.03, 0.02, 0.01)
            }
        }

        Body {
            id: mutableCompoundBody
            shape: MutableCompoundShape {
                shapes: [
                    BoxShape {
                        extents: Qt.vector3d(1, 1.5, 2)
                        position: Qt.vector3d(1, 0, 0)
                    },
                    SphereShape {
                        diameter: 2
                        position: Qt.vector3d(-1, 0, 0)
                    }
                ]
            }
            objectLayer: moving
            motionType: Body.Dynamic
            position: Qt.vector3d(25, 20, 0)
            Model {
                source: "#Cube"
                position: Qt.vector3d(1, 0, 0)
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[mutableCompoundBody.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(0.01, 0.015, 0.02)
            }
            Model {
                source: "#Sphere"
                position: Qt.vector3d(-1, 0, 0)
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[mutableCompoundBody.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(0.02, 0.02, 0.02)
            }
        }

        Body {
            id: offsetComBody
            shape: BoxShape {
                extents: Qt.vector3d(4, 0.5, 0.5)
            }
            offsetCenterOfMass: Qt.vector3d(-1, 0, 0)
            objectLayer: moving
            motionType: Body.Dynamic
            position: Qt.vector3d(30, 20, 0)
            Model {
                source: "#Cube"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[offsetComBody.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(0.04, 0.005, 0.005)
            }
        }
    }

    SettingsView {}
}
