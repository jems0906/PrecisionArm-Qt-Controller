#include "collisiondetector.h"

#include <algorithm>
#include <limits>
#include <utility>

void CollisionDetector::setObstacles(std::vector<SphereObstacle> obstacles)
{
    m_obstacles = std::move(obstacles);
}

const std::vector<SphereObstacle>& CollisionDetector::obstacles() const
{
    return m_obstacles;
}

bool CollisionDetector::pointCollides(const Pose& pose) const
{
    const QVector3D point(static_cast<float>(pose.x), static_cast<float>(pose.y), static_cast<float>(pose.z));

    for (const SphereObstacle& obstacle : m_obstacles) {
        if ((point - obstacle.center).length() <= obstacle.radius) {
            return true;
        }
    }

    return false;
}

bool CollisionDetector::segmentCollides(const Pose& a, const Pose& b) const
{
    const QVector3D start(static_cast<float>(a.x), static_cast<float>(a.y), static_cast<float>(a.z));
    const QVector3D end(static_cast<float>(b.x), static_cast<float>(b.y), static_cast<float>(b.z));
    const QVector3D segment = end - start;
    const float segmentLengthSq = QVector3D::dotProduct(segment, segment);

    if (segmentLengthSq <= 1e-8f) {
        return pointCollides(a);
    }

    for (const SphereObstacle& obstacle : m_obstacles) {
        const QVector3D toCenter = obstacle.center - start;
        const float t = std::clamp(QVector3D::dotProduct(toCenter, segment) / segmentLengthSq, 0.0f, 1.0f);
        const QVector3D closest = start + t * segment;

        if ((closest - obstacle.center).length() <= obstacle.radius) {
            return true;
        }
    }

    return false;
}

double CollisionDetector::pointClearance(const Pose& pose) const
{
    if (m_obstacles.empty()) {
        return std::numeric_limits<double>::infinity();
    }

    const QVector3D point(static_cast<float>(pose.x), static_cast<float>(pose.y), static_cast<float>(pose.z));
    double minClearance = std::numeric_limits<double>::infinity();

    for (const SphereObstacle& obstacle : m_obstacles) {
        const double clearance = static_cast<double>((point - obstacle.center).length()) - obstacle.radius;
        minClearance = std::min(minClearance, clearance);
    }

    return minClearance;
}

double CollisionDetector::segmentClearance(const Pose& a, const Pose& b) const
{
    if (m_obstacles.empty()) {
        return std::numeric_limits<double>::infinity();
    }

    const QVector3D start(static_cast<float>(a.x), static_cast<float>(a.y), static_cast<float>(a.z));
    const QVector3D end(static_cast<float>(b.x), static_cast<float>(b.y), static_cast<float>(b.z));
    const QVector3D segment = end - start;
    const float segmentLengthSq = QVector3D::dotProduct(segment, segment);

    if (segmentLengthSq <= 1e-8f) {
        return pointClearance(a);
    }

    double minClearance = std::numeric_limits<double>::infinity();

    for (const SphereObstacle& obstacle : m_obstacles) {
        const QVector3D toCenter = obstacle.center - start;
        const float t = std::clamp(QVector3D::dotProduct(toCenter, segment) / segmentLengthSq, 0.0f, 1.0f);
        const QVector3D closest = start + t * segment;
        const double clearance = static_cast<double>((closest - obstacle.center).length()) - obstacle.radius;
        minClearance = std::min(minClearance, clearance);
    }

    return minClearance;
}
