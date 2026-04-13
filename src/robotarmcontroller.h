#pragma once

#include "collisiondetector.h"
#include "kinematics.h"

#include <QTimer>
#include <QElapsedTimer>
#include <QStringList>
#include <QVariantList>
#include <QVector>
#include <QString>
#include <array>

struct TimedWaypoint {
    Pose pose;
    int dwellMs = 300;
};

class RobotArmController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList joints READ joints NOTIFY jointsChanged)
    Q_PROPERTY(double tcpX READ tcpX NOTIFY tcpPoseChanged)
    Q_PROPERTY(double tcpY READ tcpY NOTIFY tcpPoseChanged)
    Q_PROPERTY(double tcpZ READ tcpZ NOTIFY tcpPoseChanged)
    Q_PROPERTY(bool emergencyStop READ emergencyStop NOTIFY emergencyStopChanged)
    Q_PROPERTY(bool cadaverMode READ cadaverMode WRITE setCadaverMode NOTIFY cadaverModeChanged)
    Q_PROPERTY(bool playbackActive READ playbackActive NOTIFY playbackStateChanged)
    Q_PROPERTY(bool softStopActive READ softStopActive NOTIFY playbackStateChanged)
    Q_PROPERTY(double jogStepRad READ jogStepRad WRITE setJogStepRad NOTIFY jogSettingsChanged)
    Q_PROPERTY(int playbackIntervalMs READ playbackIntervalMs WRITE setPlaybackIntervalMs NOTIFY jogSettingsChanged)
    Q_PROPERTY(int waypointDwellMs READ waypointDwellMs WRITE setWaypointDwellMs NOTIFY jogSettingsChanged)
    Q_PROPERTY(double maxLinearStepM READ maxLinearStepM WRITE setMaxLinearStepM NOTIFY motionSettingsChanged)
    Q_PROPERTY(double maxAngularStepRad READ maxAngularStepRad WRITE setMaxAngularStepRad NOTIFY motionSettingsChanged)
    Q_PROPERTY(QString sessionFilePath READ sessionFilePath WRITE setSessionFilePath NOTIFY sessionFilePathChanged)
    Q_PROPERTY(double minClearance READ minClearance NOTIFY safetyMetricsChanged)
    Q_PROPERTY(double safetyScore READ safetyScore NOTIFY safetyMetricsChanged)
    Q_PROPERTY(QVariantList safetyTrend READ safetyTrend NOTIFY safetyMetricsChanged)
    Q_PROPERTY(double linearSpeedMps READ linearSpeedMps NOTIFY motionTelemetryChanged)
    Q_PROPERTY(double linearAccelMps2 READ linearAccelMps2 NOTIFY motionTelemetryChanged)
    Q_PROPERTY(QVariantList speedTrend READ speedTrend NOTIFY motionTelemetryChanged)
    Q_PROPERTY(QVariantList accelTrend READ accelTrend NOTIFY motionTelemetryChanged)
    Q_PROPERTY(double accelAlarmThreshold READ accelAlarmThreshold WRITE setAccelAlarmThreshold NOTIFY alarmSettingsChanged)
    Q_PROPERTY(double clearanceAlarmThreshold READ clearanceAlarmThreshold WRITE setClearanceAlarmThreshold NOTIFY alarmSettingsChanged)
    Q_PROPERTY(bool highAccelAlarm READ highAccelAlarm NOTIFY alarmsChanged)
    Q_PROPERTY(bool lowClearanceAlarm READ lowClearanceAlarm NOTIFY alarmsChanged)
    Q_PROPERTY(QString currentProcedurePhase READ currentProcedurePhase NOTIFY procedurePhaseChanged)
    Q_PROPERTY(QVariantList procedureLog READ procedureLog NOTIFY procedureLogChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)

public:
    explicit RobotArmController(QObject* parent = nullptr);

    QVariantList joints() const;
    double tcpX() const;
    double tcpY() const;
    double tcpZ() const;
    bool emergencyStop() const;
    bool cadaverMode() const;
    bool playbackActive() const;
    bool softStopActive() const;
    double jogStepRad() const;
    int playbackIntervalMs() const;
    int waypointDwellMs() const;
    double maxLinearStepM() const;
    double maxAngularStepRad() const;
    QString sessionFilePath() const;
    double minClearance() const;
    double safetyScore() const;
    QVariantList safetyTrend() const;
    double linearSpeedMps() const;
    double linearAccelMps2() const;
    QVariantList speedTrend() const;
    QVariantList accelTrend() const;
    double accelAlarmThreshold() const;
    double clearanceAlarmThreshold() const;
    bool highAccelAlarm() const;
    bool lowClearanceAlarm() const;
    QString currentProcedurePhase() const;
    QVariantList procedureLog() const;
    QString statusMessage() const;

    Q_INVOKABLE void setJoint(int index, double radians);
    Q_INVOKABLE void jogJoint(int index, int direction);
    Q_INVOKABLE bool solveIK(double x, double y, double z);

    Q_INVOKABLE void loadNeedleInsertionPath();
    Q_INVOKABLE void loadBoneDrillingPath();
    Q_INVOKABLE void startPlayback();
    Q_INVOKABLE void stopPlayback();
    Q_INVOKABLE void requestSoftStop();

    Q_INVOKABLE void recordWaypoint();
    Q_INVOKABLE void clearWaypoints();
    Q_INVOKABLE void playRecordedWaypoints();

    Q_INVOKABLE void triggerEmergencyStop();
    Q_INVOKABLE void resetEmergencyStop();
    Q_INVOKABLE void setCadaverMode(bool enabled);
    Q_INVOKABLE void setJogStepRad(double radians);
    Q_INVOKABLE void setPlaybackIntervalMs(int ms);
    Q_INVOKABLE void setWaypointDwellMs(int ms);
    Q_INVOKABLE void setMaxLinearStepM(double meters);
    Q_INVOKABLE void setMaxAngularStepRad(double radians);
    Q_INVOKABLE void setAccelAlarmThreshold(double value);
    Q_INVOKABLE void setClearanceAlarmThreshold(double value);
    Q_INVOKABLE void setSessionFilePath(const QString& path);
    Q_INVOKABLE bool exportSession(const QString& path = QString());
    Q_INVOKABLE bool importWaypoints(const QString& path = QString());
    Q_INVOKABLE void clearProcedureLog();
    Q_INVOKABLE void nextProcedurePhase();
    Q_INVOKABLE void resetProcedurePhases();

signals:
    void jointsChanged();
    void tcpPoseChanged();
    void emergencyStopChanged();
    void cadaverModeChanged();
    void playbackStateChanged();
    void jogSettingsChanged();
    void motionSettingsChanged();
    void motionTelemetryChanged();
    void alarmSettingsChanged();
    void alarmsChanged();
    void sessionFilePathChanged();
    void safetyMetricsChanged();
    void procedurePhaseChanged();
    void procedureLogChanged();
    void statusMessageChanged();

private:
    static constexpr std::array<double, 6> kJointMin = {
        -3.14, -1.70, -2.80, -3.14, -2.10, -6.28
    };
    static constexpr std::array<double, 6> kJointMax = {
        3.14, 1.70, 2.80, 3.14, 2.10, 6.28
    };

    static constexpr double kWorkspaceMinX = 0.05;
    static constexpr double kWorkspaceMaxX = 0.70;
    static constexpr double kWorkspaceMinY = -0.45;
    static constexpr double kWorkspaceMaxY = 0.45;
    static constexpr double kWorkspaceMinZ = 0.02;
    static constexpr double kWorkspaceMaxZ = 0.70;

    void applyJointState(const std::array<double, 6>& joints);
    bool jointsWithinLimits(const std::array<double, 6>& joints) const;
    bool canMoveTo(const Pose& nextPose) const;
    QVector<Pose> interpolateTimedWaypoints() const;
    void updateSafetyMetrics(const Pose& fromPose, const Pose& toPose);
    void updateMotionTelemetry(const Pose& fromPose, const Pose& toPose);
    void updateAlarms();
    void logPhaseChecklistPrompt();
    void logEvent(const QString& eventText);
    void setStatus(const QString& status);

    std::array<double, 6> m_joints = { 0.0, 0.05, 0.1, 0.0, 0.0, 0.0 };
    Pose m_tcp;

    QTimer m_playbackTimer;
    QVector<Pose> m_activePath;
    int m_pathIndex = 0;

    QVector<TimedWaypoint> m_recordedWaypoints;

    CollisionDetector m_collisionDetector;
    bool m_emergencyStop = false;
    bool m_cadaverMode = false;
    bool m_playbackActive = false;
    bool m_softStopActive = false;
    double m_jogStepRad = 0.03;
    int m_playbackIntervalMs = 80;
    int m_waypointDwellMs = 300;
    int m_softStopTargetIntervalMs = 300;
    double m_maxLinearStepM = 0.01;
    double m_maxAngularStepRad = 0.08;
    QString m_sessionFilePath = "precisionarm_session.json";
    double m_minClearance = 1.0;
    double m_safetyScore = 1.0;
    QVector<double> m_safetyTrend;
    double m_linearSpeedMps = 0.0;
    double m_linearAccelMps2 = 0.0;
    QVector<double> m_speedTrend;
    QVector<double> m_accelTrend;
    double m_accelAlarmThreshold = 0.80;
    double m_clearanceAlarmThreshold = 0.02;
    bool m_highAccelAlarm = false;
    bool m_lowClearanceAlarm = false;
    double m_previousLinearSpeedMps = 0.0;
    QElapsedTimer m_motionTimer;
    qint64 m_lastMotionTimestampMs = -1;
    QStringList m_procedurePhases = {
        "1. Setup",
        "2. Targeting",
        "3. Needle Insertion",
        "4. Intervention",
        "5. Withdrawal",
        "6. Verification"
    };
    int m_currentProcedurePhaseIndex = 0;
    QVector<QString> m_procedureLog;
    QString m_statusMessage;
};
