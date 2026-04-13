import QtQuick
import QtQuick.Scene3D
import Qt3D.Core
import Qt3D.Input
import Qt3D.Render
import Qt3D.Extras

Item {
    id: root
    property var joints: [0, 0, 0, 0, 0, 0]
    property bool showObstacles: false

    Scene3D {
        anchors.fill: parent
        aspects: ["input", "logic"]

        Entity {
            id: sceneRoot

            components: [
                RenderSettings {
                    activeFrameGraph: ForwardRenderer {
                        clearColor: "#101923"
                        camera: camera
                    }
                },
                InputSettings {}
            ]

            Camera {
                id: camera
                projectionType: CameraLens.PerspectiveProjection
                position: Qt.vector3d(1.2, 1.2, 0.9)
                viewCenter: Qt.vector3d(0.2, 0.0, 0.15)
                upVector: Qt.vector3d(0, 0, 1)
            }

            DirectionalLight {
                id: keyLight
                worldDirection: Qt.vector3d(-1, -1, -1)
                intensity: 1.2
                color: "#f2f3f5"
            }

            Entity {
                components: [
                    PlaneMesh { width: 1.8; height: 1.8 },
                    PhongMaterial { diffuse: "#1c2a33" },
                    Transform { translation: Qt.vector3d(0, 0, -0.02) }
                ]
            }

            Entity {
                enabled: root.showObstacles
                components: [
                    SphereMesh { radius: 0.06 },
                    PhongMaterial { diffuse: "#8f3b3b" },
                    Transform { translation: Qt.vector3d(0.33, -0.08, 0.20) }
                ]
            }

            Entity {
                enabled: root.showObstacles
                components: [
                    SphereMesh { radius: 0.05 },
                    PhongMaterial { diffuse: "#7a2c2c" },
                    Transform { translation: Qt.vector3d(0.38, 0.04, 0.18) }
                ]
            }

            Entity {
                id: baseEntity
                property real scaleUnit: 0.6

                components: [
                    CylinderMesh { radius: 0.08; length: 0.08; rings: 50; slices: 32 },
                    PhongMaterial { diffuse: "#4fa0ff" },
                    Transform {
                        id: baseTransform
                        translation: Qt.vector3d(0, 0, 0.04)
                        rotation: fromAxisAndAngle(Qt.vector3d(0, 0, 1), (root.joints[0] || 0) * 180 / Math.PI)
                    }
                ]

                Entity {
                    id: shoulderLink
                    components: [
                        CuboidMesh { xExtent: 0.32; yExtent: 0.05; zExtent: 0.05 },
                        PhongMaterial { diffuse: "#91b6d6" },
                        Transform {
                            id: shoulderTransform
                            translation: Qt.vector3d(0.16, 0.0, 0.08)
                            rotation: fromAxisAndAngle(Qt.vector3d(0, 1, 0), -(root.joints[1] || 0) * 180 / Math.PI)
                        }
                    ]

                    Entity {
                        id: elbowLink
                        components: [
                            CuboidMesh { xExtent: 0.26; yExtent: 0.045; zExtent: 0.045 },
                            PhongMaterial { diffuse: "#c0d5ea" },
                            Transform {
                                id: elbowTransform
                                translation: Qt.vector3d(0.26, 0.0, 0.0)
                                rotation: fromAxisAndAngle(Qt.vector3d(0, 1, 0), -(root.joints[2] || 0) * 180 / Math.PI)
                            }
                        ]

                        Entity {
                            id: toolLink
                            components: [
                                CylinderMesh { radius: 0.015; length: 0.14; rings: 32; slices: 24 },
                                PhongMaterial { diffuse: "#ff7c6e" },
                                Transform {
                                    translation: Qt.vector3d(0.17, 0.0, 0.0)
                                    rotationZ: 90
                                }
                            ]
                        }
                    }
                }
            }
        }
    }
}
