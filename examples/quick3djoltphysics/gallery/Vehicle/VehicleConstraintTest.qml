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

    readonly property real wheelRadius: 0.3
    readonly property real wheelWidth: 0.1
    readonly property real halfVehicleLength: 2.0
    readonly property real halfVehicleWidth: 0.9
    readonly property real halfVehicleHeight: 0.2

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

        onFrameDone: {
            syncWheels()
            vehicleController.updateCamera()
            vehicleController.prePhysicsUpdate()
        }
    }

    ExampleTireMaxImpulseCallback {
        id: tireMaxImpulseCallback
        longitudinalFrictionScale: 10
    }

    function syncWheels() {
        const models = [wheel0, wheel1, wheel2, wheel3]
        for (let i = 0; i < models.length; ++i) {
            models[i].position = vehicleConstraint.getWheelLocalPosition(i, Qt.vector3d(0, 1, 0), Qt.vector3d(1, 0, 0))
            models[i].rotation = vehicleConstraint.getWheelLocalRotation(i, Qt.vector3d(0, 1, 0), Qt.vector3d(1, 0, 0))
        }
    }

    SampleCameraVehicleController {
        id: vehicleController
        camera: camera
        body: carBody
        vehicleConstraint: vehicleConstraint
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
            position: Qt.vector3d(0, 2.5, -5)
            clipFar: 50000
            clipNear: 1
            fieldOfView: 70

            Component.onCompleted: {
                camera.lookAt(Qt.vector3d(0, 0, 5))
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
            friction: 1.0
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
            id: carBody
            shape: BoxShape {
                extents: Qt.vector3d(halfVehicleWidth * 2, halfVehicleHeight * 2, halfVehicleLength * 2)
            }
            objectLayer: moving
            motionType: Body.Dynamic
            position: Qt.vector3d(0, 2, 0)
            offsetCenterOfMass: Qt.vector3d(0, -halfVehicleHeight, 0)
            overrideMassProperties: Body.CalculateInertia
            mass: 1500
            Model {
                source: "#Cube"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[carBody.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(halfVehicleWidth * 2 / 100, halfVehicleHeight * 2 / 100, halfVehicleLength * 2 / 100)
            }
            Model {
                id: wheel0
                source: "#Cylinder"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: "#33cc33"
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(wheelRadius * 2 / 100, wheelWidth / 100, wheelRadius * 2 / 100)
            }
            Model {
                id: wheel1
                source: "#Cylinder"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: "#33cc33"
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(wheelRadius * 2 / 100, wheelWidth / 100, wheelRadius * 2 / 100)
            }
            Model {
                id: wheel2
                source: "#Cylinder"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: "#33cc33"
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(wheelRadius * 2 / 100, wheelWidth / 100, wheelRadius * 2 / 100)
            }
            Model {
                id: wheel3
                source: "#Cylinder"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: "#33cc33"
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(wheelRadius * 2 / 100, wheelWidth / 100, wheelRadius * 2 / 100)
            }
        }

        Component {
            id: wallBoxComponent
            Body {
                id: wallBody
                shape: BoxShape {
                    extents: Qt.vector3d(1, 1, 1)
                }
                objectLayer: moving
                motionType: Body.Dynamic
                Model {
                    source: "#Cube"
                    materials: PrincipledMaterial {
                        baseColorMap: Texture {
                            source: "qrc:/images/checkers2.png"
                            scaleU: 2
                            scaleV: 2
                        }
                        baseColor: colors[wallBody.bodyID % colors.length]
                        metalness: 0.5
                        roughness: 0.1
                    }
                    scale: Qt.vector3d(0.01, 0.01, 0.01)
                }
            }
        }

        Component {
            id: rubbleBoxComponent
            Body {
                id: rubbleBody
                shape: BoxShape {
                    extents: Qt.vector3d(1, 0.2, 1)
                }
                objectLayer: moving
                motionType: Body.Dynamic
                Model {
                    source: "#Cube"
                    materials: PrincipledMaterial {
                        baseColorMap: Texture {
                            source: "qrc:/images/checkers2.png"
                            scaleU: 2
                            scaleV: 2
                        }
                        baseColor: colors[rubbleBody.bodyID % colors.length]
                        metalness: 0.5
                        roughness: 0.1
                    }
                    scale: Qt.vector3d(0.01, 0.002, 0.01)
                }
            }
        }

        Component.onCompleted: {
            for (var i = 0; i < 3; ++i) {
                for (var j = Math.floor(i / 2); j < 5 - Math.floor((i + 1) / 2); ++j) {
                    var wallPos = Qt.vector3d(2.0 + j * 1.0 + (i & 1 ? 0.5 : 0.0), 2.0 + i * 1.0, 10.0)
                    wallBoxComponent.createObject(physicsSystem.scene, { position: wallPos })
                }
            }

            for (var ri = 0; ri < 5; ++ri) {
                for (var rj = 0; rj < 5; ++rj) {
                    var rubblePos = Qt.vector3d(-5.0 + rj, 2.0 + ri * 0.2, 10.0 + 0.5 * ri)
                    rubbleBoxComponent.createObject(physicsSystem.scene, { position: rubblePos })
                }
            }
        }

        VehicleConstraint {
            id: vehicleConstraint
            body: carBody
            collisionTesterObjectLayer: moving
            collisionTester: VehicleConstraint.CastCylinder

            readonly property WheeledVehicleController wheeledController: controller as WheeledVehicleController

            onWheeledControllerChanged: {
                if (wheeledController)
                    wheeledController.tireMaxImpulseCallback = tireMaxImpulseCallback
            }

            settings: VehicleConstraintSettings {
                maxPitchRollAngle: 60
                drawConstraintSize: 0.1
                wheels: [
                    WheelSettingsWV {
                        position: Qt.vector3d(halfVehicleWidth, -0.9 * halfVehicleHeight, halfVehicleLength - 2.0 * wheelRadius)
                        radius: wheelRadius
                        width: wheelWidth
                        maxSteerAngle: 30
                        maxHandBrakeTorque: 0
                    },
                    WheelSettingsWV {
                        position: Qt.vector3d(-halfVehicleWidth, -0.9 * halfVehicleHeight, halfVehicleLength - 2.0 * wheelRadius)
                        radius: wheelRadius
                        width: wheelWidth
                        maxSteerAngle: 30
                        maxHandBrakeTorque: 0
                    },
                    WheelSettingsWV {
                        position: Qt.vector3d(halfVehicleWidth, -0.9 * halfVehicleHeight, -halfVehicleLength + 2.0 * wheelRadius)
                        radius: wheelRadius
                        width: wheelWidth
                        maxSteerAngle: 0
                    },
                    WheelSettingsWV {
                        position: Qt.vector3d(-halfVehicleWidth, -0.9 * halfVehicleHeight, -halfVehicleLength + 2.0 * wheelRadius)
                        radius: wheelRadius
                        width: wheelWidth
                        maxSteerAngle: 0
                    }
                ]
                antiRollBars: [
                    VehicleAntiRollBar { leftWheel: 0; rightWheel: 1 },
                    VehicleAntiRollBar { leftWheel: 2; rightWheel: 3 }
                ]
                controller: WheeledVehicleControllerSettings {
                    differentials: [
                        VehicleDifferentialSettings {
                            leftWheel: 0
                            rightWheel: 1
                        }
                    ]
                }
            }
        }

    }

    SettingsView {}
}
