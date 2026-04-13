#include "kinematics.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;

double clamp(double value, double low, double high)
{
    return std::max(low, std::min(value, high));
}

double normalizeAngle(double radians)
{
    while (radians > kPi) {
        radians -= 2.0 * kPi;
    }
    while (radians < -kPi) {
        radians += 2.0 * kPi;
    }
    return radians;
}
} // namespace

Pose Kinematics::forward(const std::array<double, 6>& j)
{
    const double q1 = j[0];
    const double q2 = j[1];
    const double q3 = j[2];

    const double reach = kLink2 * std::cos(q2) + kLink3 * std::cos(q2 + q3) + kTool;
    const double x = std::cos(q1) * reach;
    const double y = std::sin(q1) * reach;
    const double z = kBaseHeight + kLink2 * std::sin(q2) + kLink3 * std::sin(q2 + q3);

    Pose pose;
    pose.x = x;
    pose.y = y;
    pose.z = z;
    pose.roll = j[3];
    pose.pitch = j[4];
    pose.yaw = j[5];
    return pose;
}

std::optional<std::array<double, 6>> Kinematics::inverse(const Pose& target)
{
    std::array<double, 6> q = { 0.0, 0.0, 0.0, target.roll, target.pitch, target.yaw };

    q[0] = std::atan2(target.y, target.x);

    const double radial = std::hypot(target.x, target.y) - kTool;
    const double z = target.z - kBaseHeight;

    const double cosQ3 = (radial * radial + z * z - kLink2 * kLink2 - kLink3 * kLink3)
        / (2.0 * kLink2 * kLink3);

    if (cosQ3 < -1.0 || cosQ3 > 1.0) {
        return std::nullopt;
    }

    q[2] = std::acos(clamp(cosQ3, -1.0, 1.0));

    const double k1 = kLink2 + kLink3 * std::cos(q[2]);
    const double k2 = kLink3 * std::sin(q[2]);
    q[1] = std::atan2(z, radial) - std::atan2(k2, k1);

    for (double& angle : q) {
        angle = normalizeAngle(angle);
    }

    return q;
}
