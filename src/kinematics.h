#pragma once

#include <array>
#include <optional>

struct Pose {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double roll = 0.0;
    double pitch = 0.0;
    double yaw = 0.0;
};

class Kinematics {
public:
    static constexpr double kBaseHeight = 0.25;
    static constexpr double kLink2 = 0.30;
    static constexpr double kLink3 = 0.25;
    static constexpr double kTool = 0.10;

    static Pose forward(const std::array<double, 6>& jointsRad);
    static std::optional<std::array<double, 6>> inverse(const Pose& target);
};
