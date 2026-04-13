cmake_minimum_required(VERSION 3.21)
project(PrecisionArmQtController VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

option(BUILD_TESTING "Build unit tests" ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    3DCore
    3DInput
    3DRender
    3DExtras
)

qt_standard_project_setup()
qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

qt_add_executable(precisionarm_app
    src/main.cpp
    src/robotarmcontroller.cpp
    src/kinematics.cpp
    src/pathplanner.cpp
    src/collisiondetector.cpp
)

target_include_directories(precisionarm_app PRIVATE src)

target_link_libraries(precisionarm_app PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::3DCore
    Qt6::3DInput
    Qt6::3DRender
    Qt6::3DExtras
)

qt_add_qml_module(precisionarm_app
    URI PrecisionArm
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/ArmView3D.qml
)

install(TARGETS precisionarm_app
    RUNTIME DESTINATION bin
)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
