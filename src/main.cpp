#include "robotarmcontroller.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    RobotArmController controller;
    engine.rootContext()->setContextProperty("robotController", &controller);

    engine.loadFromModule("PrecisionArm", "Main");
    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
