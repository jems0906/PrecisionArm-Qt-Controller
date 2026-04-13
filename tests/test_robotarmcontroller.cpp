#include <QtTest/QtTest>

#include "robotarmcontroller.h"

#include <QDir>
#include <QTemporaryDir>
#include <cmath>

class RobotArmControllerTests : public QObject {
    Q_OBJECT

private slots:
    void exportImportWaypointsRoundTrip();
    void softStopActivatesDuringPlayback();
    void procedurePhasesAdvanceAndReset();
    void motionSettingsClampToSafeRange();
    void safetyTrendUpdatesInCadaverMode();
    void motionTelemetryUpdatesAfterJointMove();
    void alarmThresholdsClampToSafeRange();
};

void RobotArmControllerTests::exportImportWaypointsRoundTrip()
{
    RobotArmController controller;

    controller.recordWaypoint();
    controller.setJoint(0, 0.1);
    controller.recordWaypoint();

    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString filePath = QDir(tempDir.path()).filePath("session.json");
    QVERIFY(controller.exportSession(filePath));

    controller.clearWaypoints();
    QVERIFY(controller.importWaypoints(filePath));

    controller.playRecordedWaypoints();
    QVERIFY(controller.playbackActive());
    controller.stopPlayback();
}

void RobotArmControllerTests::softStopActivatesDuringPlayback()
{
    RobotArmController controller;

    controller.loadNeedleInsertionPath();
    controller.startPlayback();
    QVERIFY(controller.playbackActive());

    controller.requestSoftStop();
    QVERIFY(controller.softStopActive());

    controller.stopPlayback();
}

void RobotArmControllerTests::procedurePhasesAdvanceAndReset()
{
    RobotArmController controller;

    QCOMPARE(controller.currentProcedurePhase(), QString("1. Setup"));
    controller.nextProcedurePhase();
    QCOMPARE(controller.currentProcedurePhase(), QString("2. Targeting"));
    controller.resetProcedurePhases();
    QCOMPARE(controller.currentProcedurePhase(), QString("1. Setup"));
}

void RobotArmControllerTests::motionSettingsClampToSafeRange()
{
    RobotArmController controller;

    controller.setMaxLinearStepM(1.0);
    QVERIFY(controller.maxLinearStepM() <= 0.05);
    controller.setMaxLinearStepM(0.0001);
    QVERIFY(controller.maxLinearStepM() >= 0.002);

    controller.setMaxAngularStepRad(1.0);
    QVERIFY(controller.maxAngularStepRad() <= 0.40);
    controller.setMaxAngularStepRad(0.0001);
    QVERIFY(controller.maxAngularStepRad() >= 0.01);
}

void RobotArmControllerTests::safetyTrendUpdatesInCadaverMode()
{
    RobotArmController controller;
    controller.setCadaverMode(true);

    const QVariantList initialTrend = controller.safetyTrend();
    controller.setJoint(1, 0.15);
    const QVariantList updatedTrend = controller.safetyTrend();

    QVERIFY(updatedTrend.size() >= initialTrend.size());
}

void RobotArmControllerTests::motionTelemetryUpdatesAfterJointMove()
{
    RobotArmController controller;

    controller.setJoint(1, 0.20);
    QTest::qWait(5);
    controller.setJoint(1, 0.25);

    QVERIFY(controller.linearSpeedMps() >= 0.0);
    QVERIFY(std::isfinite(controller.linearAccelMps2()));
    QVERIFY(!controller.speedTrend().isEmpty());
    QVERIFY(!controller.accelTrend().isEmpty());
}

void RobotArmControllerTests::alarmThresholdsClampToSafeRange()
{
    RobotArmController controller;

    controller.setAccelAlarmThreshold(20.0);
    QVERIFY(controller.accelAlarmThreshold() <= 5.0);
    controller.setAccelAlarmThreshold(0.001);
    QVERIFY(controller.accelAlarmThreshold() >= 0.05);

    controller.setClearanceAlarmThreshold(1.0);
    QVERIFY(controller.clearanceAlarmThreshold() <= 0.10);
    controller.setClearanceAlarmThreshold(0.00001);
    QVERIFY(controller.clearanceAlarmThreshold() >= 0.001);
}

QTEST_MAIN(RobotArmControllerTests)
#include "test_robotarmcontroller.moc"
