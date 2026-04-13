#pragma once

#include "kinematics.h"

#include <QVector3D>
#include <vector>

struct SphereObstacle {
    QVector3D center;
    float radius = 0.1f;
};

class CollisionDetector {
public:
    void setObstacles(std::vector<SphereObstacle> obstacles);
    const std::vector<SphereObstacle>& obstacles() const;

    bool pointCollides(const Pose& pose) const;
    bool segmentCollides(const Pose& a, const Pose& b) const;
    double pointClearance(const Pose& pose) const;
    double segmentClearance(const Pose& a, const Pose& b) const;

private:
    std::vector<SphereObstacle> m_obstacles;
};
