#include "pathplanner.h"

#include <cmath>

QVector<Pose> PathPlanner::needleInsertionPath()
{
    QVector<Pose> path;
    path.reserve(25);

    const double x = 0.38;
    const double y = 0.05;
    const double startZ = 0.32;
    const double endZ = 0.15;

    for (int i = 0; i <= 24; ++i) {
        const double t = static_cast<double>(i) / 24.0;
        Pose p;
        p.x = x;
        p.y = y;
        p.z = startZ + t * (endZ - startZ);
        p.pitch = -0.25;
        path.push_back(p);
    }

    return path;
}

QVector<Pose> PathPlanner::boneDrillingPath()
{
    QVector<Pose> path;
    path.reserve(80);

    const double centerX = 0.33;
    const double centerY = -0.08;
    const double topZ = 0.30;
    const double bottomZ = 0.17;

    for (int i = 0; i < 80; ++i) {
        const double t = static_cast<double>(i) / 79.0;
        const double angle = t * 10.0 * 3.14159265358979323846;
        const double radius = 0.002 + 0.016 * t;

        Pose p;
        p.x = centerX + radius * std::cos(angle);
        p.y = centerY + radius * std::sin(angle);
        p.z = topZ + t * (bottomZ - topZ);
        p.pitch = -0.5;
        p.roll = 0.15 * std::sin(angle);
        path.push_back(p);
    }

    return path;
}
