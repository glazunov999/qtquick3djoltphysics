import QtQuick
import QtQuick.Controls
import QtQuick3D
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

    function linearBeltRotation(i) {
        return Quaternion.fromAxisAndAngle(0, 1, 0, 90 * i)
            .times(Quaternion.fromAxisAndAngle(1, 0, 0, 1))
    }

    function linearBeltPosition(i) {
        return linearBeltRotation(i).times(Qt.vector3d(50, 6, 10))
    }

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
        contactListener: ExampleConveyorBeltContactListener {
            id: contactListener
        }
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
            position: Qt.vector3d(80, 40, 80)
            clipFar: 50000
            clipNear: 1
            fieldOfView: 70

            Component.onCompleted: {
                camera.lookAt(Qt.vector3d(0, 0, 0))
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
                extents: Qt.vector3d(400, 2, 400)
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
                scale: Qt.vector3d(4, 0.02, 4)
            }
        }

        Repeater3D {
            model: 4
            Body {
                id: linearBelt
                shape: BoxShape {
                    extents: Qt.vector3d(20, 0.2, 100)
                }
                objectLayer: nonMoving
                motionType: Body.Static
                friction: 0.25 * (index + 1)
                rotation: mainWindow.linearBeltRotation(index)
                position: mainWindow.linearBeltPosition(index)
                onBodyIDChanged: contactListener.addLinearBelt(linearBelt.bodyID, linearBelt.rotation)
                Model {
                    source: "#Cube"
                    materials: PrincipledMaterial {
                        baseColorMap: Texture {
                            source: "qrc:/images/checkers2.png"
                            scaleU: 2
                            scaleV: 2
                        }
                        baseColor: "#4d4d4d"
                        metalness: 0.5
                        roughness: 0.4
                    }
                    scale: Qt.vector3d(0.2, 0.002, 1)
                }
            }
        }

        Repeater3D {
            model: 11
            Body {
                id: cargoBody
                shape: BoxShape {
                    extents: Qt.vector3d(4, 4, 4)
                }
                objectLayer: moving
                motionType: Body.Dynamic
                position: Qt.vector3d(-50 + index * 10, 10, -50)
                friction: Math.max(0, 1 - 0.1 * index)
                Model {
                    source: "#Cube"
                    materials: PrincipledMaterial {
                        baseColorMap: Texture {
                            source: "qrc:/images/checkers2.png"
                            scaleU: 2
                            scaleV: 2
                        }
                        baseColor: colors[cargoBody.bodyID % colors.length]
                        metalness: 0.5
                        roughness: 0.1
                    }
                    scale: Qt.vector3d(0.04, 0.04, 0.04)
                }
            }
        }

        Body {
            id: cylinder1
            shape: CylinderShape {
                height: 12
                diameter: 2
            }
            objectLayer: moving
            motionType: Body.Dynamic
            position: Qt.vector3d(-25, 1, -20)
            eulerRotation.z: 90
            Model {
                source: "#Cylinder"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[cylinder1.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(0.02, 0.12, 0.02)
            }
        }

        Body {
            id: cylinder2
            shape: CylinderShape {
                height: 12
                diameter: 2
            }
            objectLayer: moving
            motionType: Body.Dynamic
            position: Qt.vector3d(-25, 1, 20)
            eulerRotation.z: 90
            Model {
                source: "#Cylinder"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[cylinder2.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(0.02, 0.12, 0.02)
            }
        }

        Body {
            id: dynamicBelt
            shape: BoxShape {
                extents: Qt.vector3d(10, 0.2, 50)
                convexRadius: 0
            }
            objectLayer: moving
            motionType: Body.Dynamic
            position: Qt.vector3d(-25, 3, 0)
            onBodyIDChanged: contactListener.addLinearBelt(dynamicBelt.bodyID, dynamicBelt.rotation)
            onRotationChanged: {
                if (dynamicBelt.bodyID !== 0)
                    contactListener.addLinearBelt(dynamicBelt.bodyID, dynamicBelt.rotation)
            }
            Model {
                source: "#Cube"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: "#666666"
                    metalness: 0.5
                    roughness: 0.4
                }
                scale: Qt.vector3d(0.1, 0.002, 0.5)
            }
        }

        Body {
            id: dynamicBeltCargo
            shape: BoxShape {
                extents: Qt.vector3d(4, 4, 4)
            }
            objectLayer: moving
            motionType: Body.Dynamic
            position: Qt.vector3d(-25, 6, 15)
            friction: 1
            Model {
                source: "#Cube"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: colors[dynamicBeltCargo.bodyID % colors.length]
                    metalness: 0.5
                    roughness: 0.1
                }
                scale: Qt.vector3d(0.04, 0.04, 0.04)
            }
        }

        Body {
            id: angularBelt
            shape: BoxShape {
                extents: Qt.vector3d(40, 0.2, 40)
                convexRadius: 0
            }
            objectLayer: nonMoving
            motionType: Body.Static
            position: Qt.vector3d(10, 3, 0)
            onBodyIDChanged: contactListener.setAngularBelt(angularBelt.bodyID, angularBelt.rotation, angularBelt.position)
            Model {
                source: "#Cube"
                materials: PrincipledMaterial {
                    baseColorMap: Texture {
                        source: "qrc:/images/checkers2.png"
                        scaleU: 2
                        scaleV: 2
                    }
                    baseColor: "#3d3d3d"
                    metalness: 0.5
                    roughness: 0.4
                }
                scale: Qt.vector3d(0.4, 0.002, 0.4)
            }
        }

        Repeater3D {
            model: 7
            Body {
                id: angularCargo
                shape: BoxShape {
                    extents: Qt.vector3d(4, 4, 4)
                }
                objectLayer: moving
                motionType: Body.Dynamic
                position: Qt.vector3d(10, 10, -15 + 5 * index)
                friction: Math.max(0, 1 - 0.1 * index)
                Model {
                    source: "#Cube"
                    materials: PrincipledMaterial {
                        baseColorMap: Texture {
                            source: "qrc:/images/checkers2.png"
                            scaleU: 2
                            scaleV: 2
                        }
                        baseColor: colors[angularCargo.bodyID % colors.length]
                        metalness: 0.5
                        roughness: 0.1
                    }
                    scale: Qt.vector3d(0.04, 0.04, 0.04)
                }
            }
        }
    }

    SettingsView {}
}
