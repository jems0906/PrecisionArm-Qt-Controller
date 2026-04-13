#include "robotarmcontroller.h"

#include "pathplanner.h"

#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtMath>
#include <QtGlobal>

#include <utility>

RobotArmController::RobotArmController(QObject* parent)
    : QObject(parent)
{
    m_collisionDetector.setObstacles({
        SphereObstacle{ QVector3D(0.33f, -0.08f, 0.20f), 0.06f },
        SphereObstacle{ QVector3D(0.38f, 0.04f, 0.18f), 0.05f }
    });

    m_tcp = Kinematics::forward(m_joints);

    connect(&m_playbackTimer, &QTimer::timeout, this, [this]() {
        if (m_pathIndex >= m_activePath.size()) {
            stopPlayback();
            setStatus("Playback completed");
            return;
        }

        const Pose next = m_activePath[m_pathIndex];
        if (!canMoveTo(next)) {
            stopPlayback();
            setStatus("Safety interlock halted playback");
            return;
        }

        const auto solved = Kinematics::inverse(next);
        if (!solved.has_value()) {
            stopPlayback();
            setStatus("IK failure during playback");
            return;
        }

        applyJointState(solved.value());
        ++m_pathIndex;

        if (m_softStopActive) {
            const int nextInterval = qMin(m_playbackTimer.interval() + 25, m_softStopTargetIntervalMs);
            m_playbackTimer.setInterval(nextInterval);
            if (nextInterval >= m_softStopTargetIntervalMs) {
                stopPlayback();
                setStatus("Soft stop completed");
            }
        }
    });

    m_playbackTimer.setInterval(m_playbackIntervalMs);
    m_motionTimer.start();
    m_lastMotionTimestampMs = m_motionTimer.elapsed();
    setStatus("Ready: Jog mode");
    logEvent("Session started in jog mode");
}

QVariantList RobotArmController::joints() const
{
    QVariantList list;
    for (double j : m_joints) {
        list.push_back(j);
    }
    return list;
}

double RobotArmController::tcpX() const
{
    return m_tcp.x;
}

double RobotArmController::tcpY() const
{
    return m_tcp.y;
}

double RobotArmController::tcpZ() const
{
    return m_tcp.z;
}

bool RobotArmController::emergencyStop() const
{
    return m_emergencyStop;
}

bool RobotArmController::cadaverMode() const
{
    return m_cadaverMode;
}

bool RobotArmController::playbackActive() const
{
    return m_playbackActive;
}

bool RobotArmController::softStopActive() const
{
    return m_softStopActive;
}

double RobotArmController::jogStepRad() const
{
    return m_jogStepRad;
}

int RobotArmController::playbackIntervalMs() const
{
    return m_playbackIntervalMs;
}

int RobotArmController::waypointDwellMs() const
{
    return m_waypointDwellMs;
}

double RobotArmController::maxLinearStepM() const
{
    return m_maxLinearStepM;
}

double RobotArmController::maxAngularStepRad() const
{
    return m_maxAngularStepRad;
}

QString RobotArmController::sessionFilePath() const
{
    return m_sessionFilePath;
}

double RobotArmController::minClearance() const
{
    return m_minClearance;
}

double RobotArmController::safetyScore() const
{
    return m_safetyScore;
}

QVariantList RobotArmController::safetyTrend() const
{
    QVariantList list;
    for (double value : m_safetyTrend) {
        list.push_back(value);
    }
    return list;
}

QVariantList RobotArmController::speedTrend() const
{
    QVariantList list;
    for (double value : m_speedTrend) {
        list.push_back(value);
    }
    return list;
}

QVariantList RobotArmController::accelTrend() const
{
    QVariantList list;
    for (double value : m_accelTrend) {
        list.push_back(value);
    }
    return list;
}

double RobotArmController::linearSpeedMps() const
{
    return m_linearSpeedMps;
}

double RobotArmController::linearAccelMps2() const
{
    return m_linearAccelMps2;
}

double RobotArmController::accelAlarmThreshold() const
{
    return m_accelAlarmThreshold;
}

double RobotArmController::clearanceAlarmThreshold() const
{
    return m_clearanceAlarmThreshold;
}

bool RobotArmController::highAccelAlarm() const
{
    return m_highAccelAlarm;
}

bool RobotArmController::lowClearanceAlarm() const
{
    return m_lowClearanceAlarm;
}

QString RobotArmController::currentProcedurePhase() const
{
    return m_procedurePhases.value(m_currentProcedurePhaseIndex);
}

QVariantList RobotArmController::procedureLog() const
{
    QVariantList list;
    for (const QString& entry : m_procedureLog) {
        list.push_back(entry);
    }
    return list;
}

QString RobotArmController::statusMessage() const
{
    return m_statusMessage;
}

void RobotArmController::setJoint(int index, double radians)
{
    if (m_emergencyStop || index < 0 || index >= static_cast<int>(m_joints.size())) {
        return;
    }

    auto candidate = m_joints;
    candidate[static_cast<size_t>(index)] = radians;
    if (!jointsWithinLimits(candidate)) {
        setStatus("Joint command exceeds safety limits");
        return;
    }

    const Pose nextPose = Kinematics::forward(candidate);

    if (!canMoveTo(nextPose)) {
        setStatus("Joint command rejected by safety interlock");
        return;
    }

    applyJointState(candidate);
}

void RobotArmController::jogJoint(int index, int direction)
{
    if (index < 0 || index >= static_cast<int>(m_joints.size())) {
        return;
    }

    if (direction == 0) {
        return;
    }

    const double signedStep = direction > 0 ? m_jogStepRad : -m_jogStepRad;
    setJoint(index, m_joints[static_cast<size_t>(index)] + signedStep);
}

bool RobotArmController::solveIK(double x, double y, double z)
{
    if (m_emergencyStop) {
        return false;
    }

    Pose target;
    target.x = x;
    target.y = y;
    target.z = z;

    if (!canMoveTo(target)) {
        setStatus("IK target blocked by obstacle model");
        return false;
    }

    const auto solved = Kinematics::inverse(target);
    if (!solved.has_value()) {
        setStatus("IK target unreachable");
        return false;
    }

    if (!jointsWithinLimits(solved.value())) {
        setStatus("IK solution violates joint safety limits");
        return false;
    }

    applyJointState(solved.value());
    setStatus("IK target solved");
    logEvent(QString("IK solved to TCP [%1, %2, %3]")
                 .arg(x, 0, 'f', 3)
                 .arg(y, 0, 'f', 3)
                 .arg(z, 0, 'f', 3));
    return true;
}

void RobotArmController::loadNeedleInsertionPath()
{
    m_activePath = PathPlanner::needleInsertionPath();
    m_pathIndex = 0;
    m_currentProcedurePhaseIndex = 2;
    emit procedurePhaseChanged();
    logPhaseChecklistPrompt();
    setStatus("Loaded needle insertion path");
    logEvent("Loaded procedure path: Needle insertion");
}

void RobotArmController::loadBoneDrillingPath()
{
    m_activePath = PathPlanner::boneDrillingPath();
    m_pathIndex = 0;
    m_currentProcedurePhaseIndex = 3;
    emit procedurePhaseChanged();
    logPhaseChecklistPrompt();
    setStatus("Loaded bone drilling trajectory");
    logEvent("Loaded procedure path: Bone drilling");
}

void RobotArmController::startPlayback()
{
    if (m_emergencyStop || m_activePath.isEmpty()) {
        return;
    }

    m_softStopActive = false;
    m_playbackActive = true;
    emit playbackStateChanged();
    m_playbackTimer.setInterval(m_playbackIntervalMs);
    m_playbackTimer.start();
    setStatus("Playback started");
    logEvent("Path playback started");
}

void RobotArmController::stopPlayback()
{
    m_playbackTimer.stop();
    m_softStopActive = false;
    if (m_playbackActive) {
        m_playbackActive = false;
        emit playbackStateChanged();
        logEvent("Path playback stopped");
    }
}

void RobotArmController::requestSoftStop()
{
    if (!m_playbackActive || m_softStopActive) {
        return;
    }

    m_softStopActive = true;
    emit playbackStateChanged();
    setStatus("Soft stop requested");
    logEvent("Soft stop requested");
}

void RobotArmController::recordWaypoint()
{
    m_recordedWaypoints.push_back(TimedWaypoint{ m_tcp, m_waypointDwellMs });
    setStatus(QString("Waypoint recorded (%1)").arg(m_recordedWaypoints.size()));
    logEvent(QString("Waypoint recorded #%1 (dwell %2 ms)")
                 .arg(m_recordedWaypoints.size())
                 .arg(m_waypointDwellMs));
}

void RobotArmController::clearWaypoints()
{
    m_recordedWaypoints.clear();
    setStatus("Waypoint list cleared");
    logEvent("Waypoint list cleared");
}

void RobotArmController::playRecordedWaypoints()
{
    if (m_recordedWaypoints.isEmpty()) {
        setStatus("No waypoints recorded");
        return;
    }

    m_activePath = interpolateTimedWaypoints();
    m_pathIndex = 0;
    logEvent(QString("Loaded %1 recorded waypoints into %2 interpolated samples")
                 .arg(m_recordedWaypoints.size())
                 .arg(m_activePath.size()));
    startPlayback();
}

void RobotArmController::triggerEmergencyStop()
{
    if (m_emergencyStop) {
        return;
    }

    m_emergencyStop = true;
    stopPlayback();
    setStatus("Emergency stop active");
    logEvent("Emergency stop triggered");
    emit emergencyStopChanged();
}

void RobotArmController::resetEmergencyStop()
{
    if (!m_emergencyStop) {
        return;
    }

    m_emergencyStop = false;
    setStatus("Emergency stop reset");
    logEvent("Emergency stop reset");
    emit emergencyStopChanged();
}

void RobotArmController::setCadaverMode(bool enabled)
{
    if (m_cadaverMode == enabled) {
        return;
    }

    m_cadaverMode = enabled;
    updateSafetyMetrics(m_tcp, m_tcp);
    setStatus(enabled ? "Cadaver simulation mode enabled" : "Cadaver simulation mode disabled");
    logEvent(enabled ? "Cadaver simulation mode enabled" : "Cadaver simulation mode disabled");
    emit cadaverModeChanged();
}

void RobotArmController::setJogStepRad(double radians)
{
    const double clamped = qBound(0.005, radians, 0.25);
    if (qFuzzyCompare(m_jogStepRad, clamped)) {
        return;
    }

    m_jogStepRad = clamped;
    emit jogSettingsChanged();
}

void RobotArmController::setPlaybackIntervalMs(int ms)
{
    const int clamped = qBound(20, ms, 500);
    if (m_playbackIntervalMs == clamped) {
        return;
    }

    m_playbackIntervalMs = clamped;
    m_playbackTimer.setInterval(m_playbackIntervalMs);
    emit jogSettingsChanged();
}

void RobotArmController::setWaypointDwellMs(int ms)
{
    const int clamped = qBound(50, ms, 3000);
    if (m_waypointDwellMs == clamped) {
        return;
    }

    m_waypointDwellMs = clamped;
    emit jogSettingsChanged();
}

void RobotArmController::setMaxLinearStepM(double meters)
{
    const double clamped = qBound(0.002, meters, 0.05);
    if (qFuzzyCompare(m_maxLinearStepM, clamped)) {
        return;
    }

    m_maxLinearStepM = clamped;
    emit motionSettingsChanged();
}

void RobotArmController::setMaxAngularStepRad(double radians)
{
    const double clamped = qBound(0.01, radians, 0.40);
    if (qFuzzyCompare(m_maxAngularStepRad, clamped)) {
        return;
    }

    m_maxAngularStepRad = clamped;
    emit motionSettingsChanged();
}

void RobotArmController::setAccelAlarmThreshold(double value)
{
    const double clamped = qBound(0.05, value, 5.0);
    if (qFuzzyCompare(m_accelAlarmThreshold, clamped)) {
        return;
    }

    m_accelAlarmThreshold = clamped;
    emit alarmSettingsChanged();
    updateAlarms();
}

void RobotArmController::setClearanceAlarmThreshold(double value)
{
    const double clamped = qBound(0.001, value, 0.10);
    if (qFuzzyCompare(m_clearanceAlarmThreshold, clamped)) {
        return;
    }

    m_clearanceAlarmThreshold = clamped;
    emit alarmSettingsChanged();
    updateAlarms();
}

void RobotArmController::setSessionFilePath(const QString& path)
{
    if (path.isEmpty() || m_sessionFilePath == path) {
        return;
    }

    m_sessionFilePath = path;
    emit sessionFilePathChanged();
}

bool RobotArmController::exportSession(const QString& path)
{
    const QString targetPath = path.isEmpty() ? m_sessionFilePath : path;
    if (targetPath.isEmpty()) {
        setStatus("Export failed: empty file path");
        return false;
    }

    QJsonObject root;
    root.insert("playbackIntervalMs", m_playbackIntervalMs);
    root.insert("waypointDwellMs", m_waypointDwellMs);

    QJsonArray logArray;
    for (const QString& entry : m_procedureLog) {
        logArray.append(entry);
    }
    root.insert("procedureLog", logArray);

    QJsonArray waypointArray;
    for (const TimedWaypoint& wp : m_recordedWaypoints) {
        QJsonObject w;
        w.insert("x", wp.pose.x);
        w.insert("y", wp.pose.y);
        w.insert("z", wp.pose.z);
        w.insert("roll", wp.pose.roll);
        w.insert("pitch", wp.pose.pitch);
        w.insert("yaw", wp.pose.yaw);
        w.insert("dwellMs", wp.dwellMs);
        waypointArray.append(w);
    }
    root.insert("waypoints", waypointArray);

    QFile out(targetPath);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setStatus("Export failed: cannot open target file");
        return false;
    }

    out.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    out.close();

    if (path.isEmpty()) {
        m_sessionFilePath = targetPath;
    }
    emit sessionFilePathChanged();
    logEvent(QString("Session exported to %1").arg(targetPath));
    setStatus("Session export complete");
    return true;
}

bool RobotArmController::importWaypoints(const QString& path)
{
    const QString sourcePath = path.isEmpty() ? m_sessionFilePath : path;
    if (sourcePath.isEmpty()) {
        setStatus("Import failed: empty file path");
        return false;
    }

    QFile in(sourcePath);
    if (!in.open(QIODevice::ReadOnly)) {
        setStatus("Import failed: cannot open source file");
        return false;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(in.readAll());
    in.close();
    if (!doc.isObject()) {
        setStatus("Import failed: invalid JSON document");
        return false;
    }

    const QJsonObject root = doc.object();
    if (root.contains("playbackIntervalMs")) {
        setPlaybackIntervalMs(root.value("playbackIntervalMs").toInt(m_playbackIntervalMs));
    }
    if (root.contains("waypointDwellMs")) {
        setWaypointDwellMs(root.value("waypointDwellMs").toInt(m_waypointDwellMs));
    }

    const QJsonArray waypointArray = root.value("waypoints").toArray();
    QVector<TimedWaypoint> imported;
    imported.reserve(waypointArray.size());
    for (const QJsonValue& value : waypointArray) {
        const QJsonObject w = value.toObject();
        Pose p;
        p.x = w.value("x").toDouble();
        p.y = w.value("y").toDouble();
        p.z = w.value("z").toDouble();
        p.roll = w.value("roll").toDouble();
        p.pitch = w.value("pitch").toDouble();
        p.yaw = w.value("yaw").toDouble();

        TimedWaypoint wp;
        wp.pose = p;
        wp.dwellMs = qBound(50, w.value("dwellMs").toInt(m_waypointDwellMs), 3000);
        imported.push_back(wp);
    }

    m_recordedWaypoints = std::move(imported);
    if (path.isEmpty()) {
        m_sessionFilePath = sourcePath;
    }
    emit sessionFilePathChanged();

    logEvent(QString("Imported %1 waypoints from %2").arg(m_recordedWaypoints.size()).arg(sourcePath));
    setStatus(QString("Imported %1 waypoints").arg(m_recordedWaypoints.size()));
    return true;
}

void RobotArmController::nextProcedurePhase()
{
    if (m_currentProcedurePhaseIndex + 1 >= m_procedurePhases.size()) {
        setStatus("Procedure already at final phase");
        return;
    }

    ++m_currentProcedurePhaseIndex;
    emit procedurePhaseChanged();
    logPhaseChecklistPrompt();
    setStatus(QString("Procedure phase: %1").arg(currentProcedurePhase()));
    logEvent(QString("Procedure phase advanced to %1").arg(currentProcedurePhase()));
}

void RobotArmController::resetProcedurePhases()
{
    m_currentProcedurePhaseIndex = 0;
    emit procedurePhaseChanged();
    logPhaseChecklistPrompt();
    setStatus("Procedure phase reset to setup");
    logEvent("Procedure phases reset");
}

void RobotArmController::clearProcedureLog()
{
    m_procedureLog.clear();
    emit procedureLogChanged();
    logEvent("Procedure log cleared");
}

void RobotArmController::applyJointState(const std::array<double, 6>& joints)
{
    const Pose previousPose = m_tcp;
    m_joints = joints;
    m_tcp = Kinematics::forward(m_joints);
    updateMotionTelemetry(previousPose, m_tcp);
    updateSafetyMetrics(previousPose, m_tcp);
    emit jointsChanged();
    emit tcpPoseChanged();
}

bool RobotArmController::jointsWithinLimits(const std::array<double, 6>& joints) const
{
    for (size_t i = 0; i < joints.size(); ++i) {
        if (joints[i] < kJointMin[i] || joints[i] > kJointMax[i]) {
            return false;
        }
    }
    return true;
}

bool RobotArmController::canMoveTo(const Pose& nextPose) const
{
    if (nextPose.x < kWorkspaceMinX || nextPose.x > kWorkspaceMaxX
        || nextPose.y < kWorkspaceMinY || nextPose.y > kWorkspaceMaxY
        || nextPose.z < kWorkspaceMinZ || nextPose.z > kWorkspaceMaxZ) {
        return false;
    }

    if (!m_cadaverMode) {
        return true;
    }

    if (m_collisionDetector.pointCollides(nextPose)) {
        return false;
    }

    return !m_collisionDetector.segmentCollides(m_tcp, nextPose);
}

QVector<Pose> RobotArmController::interpolateTimedWaypoints() const
{
    QVector<Pose> samples;
    if (m_recordedWaypoints.isEmpty()) {
        return samples;
    }

    samples.push_back(m_recordedWaypoints.first().pose);

    for (int i = 0; i + 1 < m_recordedWaypoints.size(); ++i) {
        const TimedWaypoint& from = m_recordedWaypoints[i];
        const TimedWaypoint& to = m_recordedWaypoints[i + 1];

        const double dx = to.pose.x - from.pose.x;
        const double dy = to.pose.y - from.pose.y;
        const double dz = to.pose.z - from.pose.z;
        const double maxLinearDistance = qSqrt(dx * dx + dy * dy + dz * dz);
        const double dRoll = qAbs(to.pose.roll - from.pose.roll);
        const double dPitch = qAbs(to.pose.pitch - from.pose.pitch);
        const double dYaw = qAbs(to.pose.yaw - from.pose.yaw);
        const double maxAngularDistance = qMax(dRoll, qMax(dPitch, dYaw));

        const int stepsFromDwell = qMax(3, to.dwellMs / qMax(20, m_playbackIntervalMs));
        const int stepsFromLinear = qMax(1, static_cast<int>(qCeil(maxLinearDistance / m_maxLinearStepM)));
        const int stepsFromAngular = qMax(1, static_cast<int>(qCeil(maxAngularDistance / m_maxAngularStepRad)));
        const int blendSteps = qMax(stepsFromDwell, qMax(stepsFromLinear, stepsFromAngular));

        for (int step = 1; step <= blendSteps; ++step) {
            const double t = static_cast<double>(step) / static_cast<double>(blendSteps);
            const double smoothT = 3.0 * t * t - 2.0 * t * t * t;
            Pose p;
            p.x = from.pose.x + smoothT * (to.pose.x - from.pose.x);
            p.y = from.pose.y + smoothT * (to.pose.y - from.pose.y);
            p.z = from.pose.z + smoothT * (to.pose.z - from.pose.z);
            p.roll = from.pose.roll + smoothT * (to.pose.roll - from.pose.roll);
            p.pitch = from.pose.pitch + smoothT * (to.pose.pitch - from.pose.pitch);
            p.yaw = from.pose.yaw + smoothT * (to.pose.yaw - from.pose.yaw);
            samples.push_back(p);
        }
    }

    return samples;
}

void RobotArmController::updateSafetyMetrics(const Pose& fromPose, const Pose& toPose)
{
    constexpr double kEpsilon = 1e-6;

    if (!m_cadaverMode) {
        if (qAbs(m_minClearance - 1.0) > kEpsilon || qAbs(m_safetyScore - 1.0) > kEpsilon) {
            m_minClearance = 1.0;
            m_safetyScore = 1.0;
            emit safetyMetricsChanged();
            updateAlarms();
        }
        return;
    }

    const double pointClearance = m_collisionDetector.pointClearance(toPose);
    const double segmentClearance = m_collisionDetector.segmentClearance(fromPose, toPose);
    const double newClearance = qMin(pointClearance, segmentClearance);

    const double safeMarginMeters = 0.05;
    const double normalized = qBound(0.0, newClearance / safeMarginMeters, 1.0);

    if (qAbs(m_minClearance - newClearance) > kEpsilon || qAbs(m_safetyScore - normalized) > kEpsilon) {
        m_minClearance = newClearance;
        m_safetyScore = normalized;

        m_safetyTrend.push_back(m_safetyScore);
        constexpr int kMaxSafetyTrend = 80;
        if (m_safetyTrend.size() > kMaxSafetyTrend) {
            m_safetyTrend.remove(0, m_safetyTrend.size() - kMaxSafetyTrend);
        }

        emit safetyMetricsChanged();
        updateAlarms();
    }
}

void RobotArmController::updateMotionTelemetry(const Pose& fromPose, const Pose& toPose)
{
    if (!m_motionTimer.isValid()) {
        m_motionTimer.start();
        m_lastMotionTimestampMs = m_motionTimer.elapsed();
        return;
    }

    const qint64 nowMs = m_motionTimer.elapsed();
    const qint64 deltaMs = nowMs - m_lastMotionTimestampMs;
    m_lastMotionTimestampMs = nowMs;

    if (deltaMs <= 0) {
        return;
    }

    const double dt = static_cast<double>(deltaMs) / 1000.0;
    const double dx = toPose.x - fromPose.x;
    const double dy = toPose.y - fromPose.y;
    const double dz = toPose.z - fromPose.z;
    const double distance = qSqrt(dx * dx + dy * dy + dz * dz);

    const double newSpeed = distance / dt;
    const double newAccel = (newSpeed - m_previousLinearSpeedMps) / dt;

    constexpr double kEpsilon = 1e-6;
    if (qAbs(m_linearSpeedMps - newSpeed) > kEpsilon || qAbs(m_linearAccelMps2 - newAccel) > kEpsilon) {
        m_linearSpeedMps = newSpeed;
        m_linearAccelMps2 = newAccel;

        m_speedTrend.push_back(m_linearSpeedMps);
        m_accelTrend.push_back(qAbs(m_linearAccelMps2));

        constexpr int kMaxMotionTrend = 80;
        if (m_speedTrend.size() > kMaxMotionTrend) {
            m_speedTrend.remove(0, m_speedTrend.size() - kMaxMotionTrend);
        }
        if (m_accelTrend.size() > kMaxMotionTrend) {
            m_accelTrend.remove(0, m_accelTrend.size() - kMaxMotionTrend);
        }

        emit motionTelemetryChanged();
        updateAlarms();
    }

    m_previousLinearSpeedMps = newSpeed;
}

void RobotArmController::updateAlarms()
{
    const bool newHighAccelAlarm = qAbs(m_linearAccelMps2) >= m_accelAlarmThreshold;
    const bool newLowClearanceAlarm = m_cadaverMode && (m_minClearance <= m_clearanceAlarmThreshold);

    if (newHighAccelAlarm != m_highAccelAlarm || newLowClearanceAlarm != m_lowClearanceAlarm) {
        const bool risingHighAccel = !m_highAccelAlarm && newHighAccelAlarm;
        const bool risingLowClearance = !m_lowClearanceAlarm && newLowClearanceAlarm;

        m_highAccelAlarm = newHighAccelAlarm;
        m_lowClearanceAlarm = newLowClearanceAlarm;
        emit alarmsChanged();

        if (risingHighAccel) {
            logEvent(QString("Alarm: High acceleration threshold exceeded (%1 m/s^2)")
                         .arg(qAbs(m_linearAccelMps2), 0, 'f', 3));
        }
        if (risingLowClearance) {
            logEvent(QString("Alarm: Clearance below threshold (%1 m)")
                         .arg(m_minClearance, 0, 'f', 3));
        }
    }
}

void RobotArmController::logPhaseChecklistPrompt()
{
    const QString phase = m_procedurePhases.value(m_currentProcedurePhaseIndex);
    if (phase.startsWith("1.")) {
        logEvent("Checklist: Confirm sterile setup, arm homing, and instrument lock.");
    } else if (phase.startsWith("2.")) {
        logEvent("Checklist: Verify image registration and target alignment.");
    } else if (phase.startsWith("3.")) {
        logEvent("Checklist: Confirm insertion corridor and no-go regions.");
    } else if (phase.startsWith("4.")) {
        logEvent("Checklist: Monitor force cues and maintain safe clearance.");
    } else if (phase.startsWith("5.")) {
        logEvent("Checklist: Retract gradually and verify hemostasis trajectory.");
    } else {
        logEvent("Checklist: Capture final verification and archive session log.");
    }
}

void RobotArmController::setStatus(const QString& status)
{
    if (m_statusMessage == status) {
        return;
    }

    m_statusMessage = status;
    emit statusMessageChanged();
}

void RobotArmController::logEvent(const QString& eventText)
{
    const QString stamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    m_procedureLog.push_back(QString("[%1] %2").arg(stamp, eventText));

    constexpr int kMaxLogEntries = 300;
    if (m_procedureLog.size() > kMaxLogEntries) {
        m_procedureLog.remove(0, m_procedureLog.size() - kMaxLogEntries);
    }

    emit procedureLogChanged();
}
