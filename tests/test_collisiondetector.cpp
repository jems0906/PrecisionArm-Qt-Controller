#include <QtTest/QtTest>

#include "collisiondetector.h"

class CollisionDetectorTests : public QObject {
    Q_OBJECT

private slots:
    void pointCollisionDetectedInsideSphere();
    void segmentCollisionDetected();
    void segmentCollisionNotDetectedAwayFromObstacle();
    void clearanceValuesReflectDistanceToObstacle();
};

void CollisionDetectorTests::pointCollisionDetectedInsideSphere()
{
    CollisionDetector detector;
    detector.setObstacles({ SphereObstacle{ QVector3D(0.3f, 0.0f, 0.2f), 0.08f } });

    Pose p;
    p.x = 0.32;
    p.y = 0.0;
    p.z = 0.2;

    QVERIFY(detector.pointCollides(p));
}

void CollisionDetectorTests::segmentCollisionDetected()
{
    CollisionDetector detector;
    detector.setObstacles({ SphereObstacle{ QVector3D(0.3f, 0.0f, 0.2f), 0.08f } });

    Pose a;
    a.x = 0.1;
    a.y = 0.0;
    a.z = 0.2;

    Pose b;
    b.x = 0.5;
    b.y = 0.0;
    b.z = 0.2;

    QVERIFY(detector.segmentCollides(a, b));
}

void CollisionDetectorTests::segmentCollisionNotDetectedAwayFromObstacle()
{
    CollisionDetector detector;
    detector.setObstacles({ SphereObstacle{ QVector3D(0.3f, 0.0f, 0.2f), 0.08f } });

    Pose a;
    a.x = 0.1;
    a.y = 0.3;
    a.z = 0.2;

    Pose b;
    b.x = 0.5;
    b.y = 0.3;
    b.z = 0.2;

    QVERIFY(!detector.segmentCollides(a, b));
}

void CollisionDetectorTests::clearanceValuesReflectDistanceToObstacle()
{
    CollisionDetector detector;
    detector.setObstacles({ SphereObstacle{ QVector3D(0.3f, 0.0f, 0.2f), 0.08f } });

    Pose safePoint;
    safePoint.x = 0.45;
    safePoint.y = 0.0;
    safePoint.z = 0.2;
    QVERIFY(detector.pointClearance(safePoint) > 0.0);

    Pose crossingA;
    crossingA.x = 0.2;
    crossingA.y = 0.0;
    crossingA.z = 0.2;

    Pose crossingB;
    crossingB.x = 0.4;
    crossingB.y = 0.0;
    crossingB.z = 0.2;

    QVERIFY(detector.segmentClearance(crossingA, crossingB) <= 0.0);
}

QTEST_MAIN(CollisionDetectorTests)
#include "test_collisiondetector.moc"
