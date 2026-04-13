#pragma once

#include "kinematics.h"

#include <QVector>

class PathPlanner {
public:
    static QVector<Pose> needleInsertionPath();
    static QVector<Pose> boneDrillingPath();
};
