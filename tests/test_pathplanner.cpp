#include <QtTest/QtTest>

#include "pathplanner.h"

#include <algorithm>
#include <cmath>

class PathPlannerTests : public QObject {
    Q_OBJECT

private slots:
    void needleInsertionPathHasExpectedShape();
    void boneDrillingPathDescendsAndSpirals();
};

void PathPlannerTests::needleInsertionPathHasExpectedShape()
{
    const QVector<Pose> path = PathPlanner::needleInsertionPath();

    QCOMPARE(path.size(), 25);
    QVERIFY(path.first().z > path.last().z);

    for (const Pose& p : path) {
        QVERIFY(std::abs(p.x - 0.38) < 1e-6);
        QVERIFY(std::abs(p.y - 0.05) < 1e-6);
    }
}

void PathPlannerTests::boneDrillingPathDescendsAndSpirals()
{
    const QVector<Pose> path = PathPlanner::boneDrillingPath();

    QCOMPARE(path.size(), 80);
    QVERIFY(path.first().z > path.last().z);

    double maxRadius = 0.0;
    for (const Pose& p : path) {
        const double dx = p.x - 0.33;
        const double dy = p.y + 0.08;
        maxRadius = std::max(maxRadius, std::hypot(dx, dy));
    }

    QVERIFY(maxRadius > 0.015);
}

QTEST_MAIN(PathPlannerTests)
#include "test_pathplanner.moc"
