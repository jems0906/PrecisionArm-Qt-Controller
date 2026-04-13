import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PrecisionArm

ApplicationWindow {
    id: app
    width: 1360
    height: 860
    visible: true
    title: "PrecisionArm Qt Controller"
    color: "#0c141d"

    property var liveJoints: robotController.joints
    property var logItems: robotController.procedureLog
    property var safetyTrendValues: robotController.safetyTrend
    property var speedTrendValues: robotController.speedTrend
    property var accelTrendValues: robotController.accelTrend

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#0e1a24" }
            GradientStop { position: 1.0; color: "#152a36" }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 14

        Frame {
            Layout.fillHeight: true
            Layout.preferredWidth: 460
            background: Rectangle {
                color: "#132736"
                radius: 12
                border.color: "#2f526b"
            }

            ScrollView {
                anchors.fill: parent
                clip: true

                ColumnLayout {
                    width: parent.width
                    spacing: 10

                    TextField {
                        id: sessionPath
                        Layout.fillWidth: true
                        placeholderText: "Session file path"
                        text: robotController.sessionFilePath
                        onEditingFinished: robotController.setSessionFilePath(text)
                    }

                    Label {
                        text: "Surgical Arm Controls"
                        font.pixelSize: 22
                        color: "#ecf4fb"
                    }

                    Label {
                        text: robotController.statusMessage
                        color: "#c3d8e7"
                        wrapMode: Text.WordWrap
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "Phase: " + robotController.currentProcedurePhase
                            color: "#dcecf7"
                        }
                        Item { Layout.fillWidth: true }
                        Button { text: "Next Phase"; onClicked: robotController.nextProcedurePhase() }
                        Button { text: "Reset Phases"; onClicked: robotController.resetProcedurePhases() }
                    }

                    Label {
                        text: "Safety Score: " + Math.round(robotController.safetyScore * 100) + "%"
                        color: robotController.safetyScore > 0.75 ? "#89d9a3" : robotController.safetyScore > 0.45 ? "#f5c769" : "#ef7f7f"
                    }

                    Label {
                        text: "Min Clearance: " + robotController.minClearance.toFixed(3) + " m"
                        color: "#a8c2d6"
                    }

                    Label {
                        text: "Linear Speed: " + robotController.linearSpeedMps.toFixed(3) + " m/s"
                        color: "#a8c2d6"
                    }

                    Label {
                        text: "Linear Accel: " + robotController.linearAccelMps2.toFixed(3) + " m/s²"
                        color: "#a8c2d6"
                    }

                    Label {
                        text: robotController.highAccelAlarm ? "ALARM: High Acceleration" : (robotController.lowClearanceAlarm ? "ALARM: Low Clearance" : "Alarms: nominal")
                        color: robotController.highAccelAlarm || robotController.lowClearanceAlarm ? "#ef7f7f" : "#89d9a3"
                        font.bold: true
                    }

                    ProgressBar {
                        Layout.fillWidth: true
                        from: 0
                        to: 1
                        value: robotController.safetyScore
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 56
                        radius: 6
                        color: "#1a3342"
                        border.color: "#35566e"

                        Row {
                            anchors.fill: parent
                            anchors.margins: 4
                            spacing: 1

                            Repeater {
                                model: app.safetyTrendValues

                                Rectangle {
                                    required property double modelData
                                    width: Math.max(2, (parent.width - 20) / Math.max(1, app.safetyTrendValues.length))
                                    height: Math.max(2, (parent.height - 2) * modelData)
                                    anchors.bottom: parent.bottom
                                    color: modelData > 0.75 ? "#77cd96" : modelData > 0.45 ? "#e0bc62" : "#d46d6d"
                                    opacity: 0.9
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 52
                        radius: 6
                        color: "#1a3342"
                        border.color: "#35566e"

                        Row {
                            anchors.fill: parent
                            anchors.margins: 4
                            spacing: 1

                            Repeater {
                                model: app.speedTrendValues

                                Rectangle {
                                    required property double modelData
                                    width: Math.max(2, (parent.width - 20) / Math.max(1, app.speedTrendValues.length))
                                    height: Math.max(2, Math.min(parent.height - 2, modelData * 100))
                                    anchors.bottom: parent.bottom
                                    color: "#5ca6ea"
                                    opacity: 0.9
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 52
                        radius: 6
                        color: "#1a3342"
                        border.color: "#35566e"

                        Row {
                            anchors.fill: parent
                            anchors.margins: 4
                            spacing: 1

                            Repeater {
                                model: app.accelTrendValues

                                Rectangle {
                                    required property double modelData
                                    width: Math.max(2, (parent.width - 20) / Math.max(1, app.accelTrendValues.length))
                                    height: Math.max(2, Math.min(parent.height - 2, modelData * 25))
                                    anchors.bottom: parent.bottom
                                    color: "#e08a62"
                                    opacity: 0.9
                                }
                            }
                        }
                    }

                    Label {
                        text: "Safety envelope: X[0.05..0.70], Y[-0.45..0.45], Z[0.02..0.70]"
                        color: "#9db7ca"
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }

                    Repeater {
                        model: 6

                        RowLayout {
                            required property int index
                            Layout.fillWidth: true
                            spacing: 8

                            Label {
                                text: "J" + (index + 1)
                                color: "#d8e7f3"
                                Layout.preferredWidth: 28
                            }

                            Slider {
                                Layout.fillWidth: true
                                from: -3.14
                                to: 3.14
                                value: app.liveJoints[index] || 0
                                enabled: !robotController.emergencyStop
                                onMoved: robotController.setJoint(index, value)
                            }

                            Button {
                                text: "-"
                                enabled: !robotController.emergencyStop
                                onClicked: robotController.jogJoint(index, -1)
                            }

                            Button {
                                text: "+"
                                enabled: !robotController.emergencyStop
                                onClicked: robotController.jogJoint(index, 1)
                            }

                            Label {
                                text: Number(app.liveJoints[index] || 0).toFixed(2)
                                color: "#a8c2d6"
                                Layout.preferredWidth: 60
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: "#2f526b"
                    }

                    GridLayout {
                        columns: 2
                        columnSpacing: 8
                        rowSpacing: 8
                        Layout.fillWidth: true

                        Button { text: "Load Needle Path"; onClicked: robotController.loadNeedleInsertionPath() }
                        Button { text: "Load Drilling Path"; onClicked: robotController.loadBoneDrillingPath() }
                        Button { text: "Start Playback"; onClicked: robotController.startPlayback() }
                        Button { text: "Stop Playback"; onClicked: robotController.stopPlayback() }
                        Button { text: "Soft Stop"; enabled: robotController.playbackActive && !robotController.softStopActive; onClicked: robotController.requestSoftStop() }
                        Button { text: "Record Waypoint"; onClicked: robotController.recordWaypoint() }
                        Button { text: "Play Waypoints"; onClicked: robotController.playRecordedWaypoints() }
                        Button { text: "Clear Waypoints"; onClicked: robotController.clearWaypoints() }
                        Button { text: "Export Session"; onClicked: robotController.exportSession(sessionPath.text) }
                        Button { text: "Import Waypoints"; onClicked: robotController.importWaypoints(sessionPath.text) }

                        Button {
                            text: robotController.cadaverMode ? "Cadaver Mode On" : "Cadaver Mode Off"
                            onClicked: robotController.cadaverMode = !robotController.cadaverMode
                        }
                    }

                    Label {
                        text: "Jog Step (rad): " + robotController.jogStepRad.toFixed(3)
                        color: "#dcecf7"
                    }

                    Slider {
                        Layout.fillWidth: true
                        from: 0.005
                        to: 0.25
                        value: robotController.jogStepRad
                        onMoved: robotController.setJogStepRad(value)
                    }

                    Label {
                        text: "Playback Interval (ms): " + robotController.playbackIntervalMs
                        color: "#dcecf7"
                    }

                    Slider {
                        Layout.fillWidth: true
                        from: 20
                        to: 500
                        stepSize: 5
                        value: robotController.playbackIntervalMs
                        onMoved: robotController.setPlaybackIntervalMs(Math.round(value))
                    }

                    Label {
                        text: "Waypoint Dwell (ms): " + robotController.waypointDwellMs
                        color: "#dcecf7"
                    }

                    Slider {
                        Layout.fillWidth: true
                        from: 50
                        to: 3000
                        stepSize: 50
                        value: robotController.waypointDwellMs
                        onMoved: robotController.setWaypointDwellMs(Math.round(value))
                    }

                    Label {
                        text: "Max Linear Step (m): " + robotController.maxLinearStepM.toFixed(3)
                        color: "#dcecf7"
                    }

                    Slider {
                        Layout.fillWidth: true
                        from: 0.002
                        to: 0.05
                        value: robotController.maxLinearStepM
                        onMoved: robotController.setMaxLinearStepM(value)
                    }

                    Label {
                        text: "Max Angular Step (rad): " + robotController.maxAngularStepRad.toFixed(3)
                        color: "#dcecf7"
                    }

                    Slider {
                        Layout.fillWidth: true
                        from: 0.01
                        to: 0.40
                        value: robotController.maxAngularStepRad
                        onMoved: robotController.setMaxAngularStepRad(value)
                    }

                    Label {
                        text: "Accel Alarm Threshold (m/s²): " + robotController.accelAlarmThreshold.toFixed(2)
                        color: "#dcecf7"
                    }

                    Slider {
                        Layout.fillWidth: true
                        from: 0.05
                        to: 5.0
                        value: robotController.accelAlarmThreshold
                        onMoved: robotController.setAccelAlarmThreshold(value)
                    }

                    Label {
                        text: "Clearance Alarm Threshold (m): " + robotController.clearanceAlarmThreshold.toFixed(3)
                        color: "#dcecf7"
                    }

                    Slider {
                        Layout.fillWidth: true
                        from: 0.001
                        to: 0.10
                        value: robotController.clearanceAlarmThreshold
                        onMoved: robotController.setClearanceAlarmThreshold(value)
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: "#2f526b"
                    }

                    Label {
                        text: "IK Target (TCP)"
                        color: "#dcecf7"
                        font.pixelSize: 16
                    }

                    RowLayout {
                        spacing: 8
                        Layout.fillWidth: true

                        TextField { id: tx; text: "0.35"; Layout.fillWidth: true }
                        TextField { id: ty; text: "0.00"; Layout.fillWidth: true }
                        TextField { id: tz; text: "0.24"; Layout.fillWidth: true }

                        Button {
                            text: "Solve"
                            onClicked: robotController.solveIK(Number(tx.text), Number(ty.text), Number(tz.text))
                        }
                    }

                    Label {
                        text: "TCP: "
                            + robotController.tcpX.toFixed(3) + ", "
                            + robotController.tcpY.toFixed(3) + ", "
                            + robotController.tcpZ.toFixed(3)
                        color: "#9ec2dd"
                    }

                    RowLayout {
                        spacing: 8
                        Button {
                            text: "EMERGENCY STOP"
                            highlighted: true
                            enabled: !robotController.emergencyStop
                            onClicked: robotController.triggerEmergencyStop()
                        }

                        Button {
                            text: "Reset E-Stop"
                            enabled: robotController.emergencyStop
                            onClicked: robotController.resetEmergencyStop()
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: "#2f526b"
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "Procedure Timeline"
                            color: "#e3f0f9"
                            font.pixelSize: 16
                        }
                        Item { Layout.fillWidth: true }
                        Button {
                            text: "Clear Log"
                            onClicked: robotController.clearProcedureLog()
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 160
                        model: app.logItems
                        clip: true
                        delegate: Label {
                            width: ListView.view.width
                            text: modelData
                            color: "#afc9db"
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        Frame {
            Layout.fillWidth: true
            Layout.fillHeight: true
            background: Rectangle {
                color: "#102331"
                radius: 12
                border.color: "#2f526b"
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 8

                Label {
                    text: "6-DOF Visualization"
                    color: "#e8f2fb"
                    font.pixelSize: 20
                }

                ArmView3D {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    joints: app.liveJoints
                    showObstacles: robotController.cadaverMode
                }
            }
        }
    }

    Connections {
        target: robotController
        function onJointsChanged() {
            app.liveJoints = robotController.joints
        }
        function onProcedureLogChanged() {
            app.logItems = robotController.procedureLog
        }
        function onSessionFilePathChanged() {
            sessionPath.text = robotController.sessionFilePath
        }
        function onSafetyMetricsChanged() {
            app.safetyTrendValues = robotController.safetyTrend
        }
        function onMotionTelemetryChanged() {
            app.speedTrendValues = robotController.speedTrend
            app.accelTrendValues = robotController.accelTrend
        }
    }
}
