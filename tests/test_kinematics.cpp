#include <QtTest/QtTest>

#include <cmath>

#include "kinematics.h"

class KinematicsTests : public QObject {
    Q_OBJECT

private slots:
    void forwardProducesReasonableTcp();
    void inverseAndForwardRoundTrip();
    void inverseRejectsOutOfReachTarget();
    void inverseSupportsDifferentBaseAngles();
};

void KinematicsTests::forwardProducesReasonableTcp()
{
    const std::array<double, 6> joints = { 0.0, 0.2, 0.1, 0.0, 0.0, 0.0 };
    const Pose pose = Kinematics::forward(joints);

    QVERIFY(pose.x > 0.5);
    QVERIFY(std::abs(pose.y) < 1e-6);
    QVERIFY(pose.z > 0.30);
}

void KinematicsTests::inverseAndForwardRoundTrip()
{
    Pose target;
    target.x = 0.42;
    target.y = 0.10;
    target.z = 0.27;

    const auto solved = Kinematics::inverse(target);
    QVERIFY(solved.has_value());

    const Pose result = Kinematics::forward(solved.value());
    QVERIFY(std::abs(result.x - target.x) < 0.02);
    QVERIFY(std::abs(result.y - target.y) < 0.02);
    QVERIFY(std::abs(result.z - target.z) < 0.02);
}

void KinematicsTests::inverseRejectsOutOfReachTarget()
{
    Pose target;
    target.x = 2.0;
    target.y = 2.0;
    target.z = 2.0;

    const auto solved = Kinematics::inverse(target);
    QVERIFY(!solved.has_value());
}

void KinematicsTests::inverseSupportsDifferentBaseAngles()
{
    Pose target;
    target.x = 0.25;
    target.y = -0.24;
    target.z = 0.28;

    const auto solved = Kinematics::inverse(target);
    QVERIFY(solved.has_value());

    const Pose result = Kinematics::forward(solved.value());
    QVERIFY(std::abs(result.x - target.x) < 0.02);
    QVERIFY(std::abs(result.y - target.y) < 0.02);
    QVERIFY(std::abs(result.z - target.z) < 0.02);
}

QTEST_MAIN(KinematicsTests)
#include "test_kinematics.moc"
